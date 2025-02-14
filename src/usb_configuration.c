/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: 2025 Sagemcom
**
** This code is subject to the terms of the BSD+Patent license.
**
** See LICENSE file for more details.
**
****************************************************************************/
#include "usb.h"

#define ME "configuration"

static char device_name[MAX_ID_SIZE];

/**
 * @brief Deletes a configuration object.
 *
 * @param device The device object.
 * @param conf The configuration object.
 * @return int The status of the operation.
 */
int configuration_delete_object(amxd_object_t* device, amxd_object_t* conf) {
    if((device == NULL) || (conf == NULL)) {
        return -1;                                 // Add null check
    }
    SAH_TRACEZ_NOTICE(ME, "Delete Configuration object...");
    int rv = -1;
    int index;
    amxd_trans_t trans;
    amxd_trans_init(&trans);

    char* device_path = amxd_object_get_path(device, AMXD_OBJECT_INDEXED);
    when_null_trace(device_path, exit, ERROR, "Problem getting device path");

    amxd_trans_select_pathf(&trans, "%s.Configuration.", device_path);
    index = amxd_object_get_index(conf);
    amxd_trans_del_inst(&trans, index, NULL);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);

    rv = amxd_trans_apply(&trans, get_dm());

    when_failed_trace(rv, exit, ERROR, "Problem applying data model transaction - %i", rv);

exit:
    free(device_path);
    amxd_trans_clean(&trans);
    return rv;
}

/**
 * @brief Creates a configuration object.
 *
 * @param device The device object.
 * @param id The configuration ID.
 * @param error The error code.
 * @param nb_interfaces The number of interfaces.
 * @return amxd_object_t* The configuration object.
 */
amxd_object_t* configuration_create_object(amxd_object_t* device, const char* id, int* error, int nb_interfaces) {
    if((device == NULL) || (id == NULL)) {
        return NULL;                               // Add null check
    }
    int rv = -1;
    amxd_trans_t trans;
    amxc_string_t search;
    amxd_object_t* conf = NULL;
    char* sysfs_id = NULL;

    amxc_string_init(&search, 0);
    amxd_trans_init(&trans);

    char* device_path = amxd_object_get_path(device, AMXD_OBJECT_INDEXED);
    when_null_trace(device_path, exit, ERROR, "Problem getting device path");

    SAH_TRACEZ_NOTICE(ME, "Create Configuration %s... nb_interfaces: %d", id, nb_interfaces);
    amxd_trans_select_pathf(&trans, "%s.Configuration.", device_path);
    amxd_trans_add_inst(&trans, 0, NULL);
    uint32_t configuration_number = strtol(id, (char**) NULL, 10);
    amxd_trans_set_value(uint32_t, &trans, "ConfigurationNumber", configuration_number);

    rv = amxd_trans_apply(&trans, get_dm());
    when_failed_trace(rv, exit, ERROR, "Problem applying data model transaction - %i", rv);

    amxc_string_setf(&search, "%s.Configuration.[ConfigurationNumber==%d]", device_path, configuration_number);
    conf = amxd_dm_findf(get_dm(), "%s", amxc_string_get(&search, 0));
    when_null_trace(conf, exit, ERROR, "Problem amxd_dm_findf ");

    // Create interfaces
    sysfs_id = amxd_object_get_value(cstring_t, device, "SysfsId", NULL);
    when_null_trace(sysfs_id, exit, ERROR, "Problem reading SysfsId");

    strlcpy(device_name, sysfs_id, sizeof(device_name));
    char interface_id[80];
    for(int i = 0; i < nb_interfaces; i++) {
        snprintf(interface_id, sizeof(interface_id), "%s.%d", id, i);
        if(strlen(interface_id) < MAX_ID_SIZE) {
            amxd_object_t* interface = interface_create_object(conf, interface_id, error);
            if((interface != NULL) && (*error != 0)) {
                interface_delete_object(conf, interface);
            }
        } else {
            SAH_TRACEZ_ERROR(ME, "Interface ID too long: %zu", strlen(interface_id));
        }
    }
    rv = 0;
exit:
    *error = rv;
    free(sysfs_id);
    free(device_path);
    amxd_trans_clean(&trans);
    amxc_string_clean(&search);
    return conf;
}

/**
 * @brief Deletes an interface object.
 *
 * @param conf The configuration object.
 * @param interface The interface object.
 * @return int The status of the operation.
 */
int interface_delete_object(amxd_object_t* conf, amxd_object_t* interface) {
    if((conf == NULL) || (interface == NULL)) {
        return -1;                                    // Add null check
    }
    SAH_TRACEZ_NOTICE(ME, "Delete Interface object...");
    int rv = -1;
    int index;
    amxd_trans_t trans;
    amxd_trans_init(&trans);

    char* conf_path = amxd_object_get_path(conf, AMXD_OBJECT_INDEXED);
    when_null_trace(conf_path, exit, ERROR, "Problem getting configuration path");

    amxd_trans_select_pathf(&trans, "%s.Interface.", conf_path);
    index = amxd_object_get_index(interface);
    amxd_trans_del_inst(&trans, index, NULL);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);

    rv = amxd_trans_apply(&trans, get_dm());

    when_failed_trace(rv, exit, ERROR, "Problem applying data model transaction - %i", rv);
exit:
    free(conf_path);
    amxd_trans_clean(&trans);
    return rv;
}

/**
 * @brief Creates an interface object.
 *
 * @param conf The configuration object.
 * @param id The interface ID.
 * @param error The error code.
 * @return amxd_object_t* The interface object.
 */
amxd_object_t* interface_create_object(amxd_object_t* conf, const char* id, int* error) {
    if((conf == NULL) || (id == NULL)) {
        return NULL;                             // Add null check
    }
    int rv = -1;
    amxd_trans_t trans;
    amxc_string_t search;
    amxd_object_t* intf = NULL;

    amxc_string_init(&search, 0);
    amxd_trans_init(&trans);

    char* conf_path = amxd_object_get_path(conf, AMXD_OBJECT_INDEXED);
    when_null_trace(conf_path, exit, ERROR, "Problem getting configuration path");

    SAH_TRACEZ_NOTICE(ME, "Create Interface %s...", id);
    amxd_trans_select_pathf(&trans, "%s.Interface.", conf_path);
    amxd_trans_add_inst(&trans, 0, NULL);
    amxd_trans_set_value(uint32_t, &trans, "InterfaceNumber", 0);

    rv = amxd_trans_apply(&trans, get_dm());
    when_failed_trace(rv, exit, ERROR, "Problem applying data model transaction - %i", rv);

    amxc_string_setf(&search, "%s.Interface.[InterfaceNumber==0]", conf_path);
    intf = amxd_dm_findf(get_dm(), "%s", amxc_string_get(&search, 0));
    when_null_trace(intf, exit, ERROR, "Problem amxd_dm_findf ");

    // Set parameters
    rv = interface_set_info(intf, id);

exit:
    *error = rv;
    free(conf_path);
    amxd_trans_clean(&trans);
    amxc_string_clean(&search);
    return intf;
}

/**
 * @brief Sets interface information from sysfs.
 *
 * @param intf The interface object.
 * @param id The interface ID.
 * @return int The status of the operation.
 */
int interface_set_info(amxd_object_t* intf, const char* id) {
    if((intf == NULL) || (id == NULL)) {
        return -1;                             // Add null check
    }
    int rv = -1;
    struct sysfs_device* device = NULL;
    struct dlist* attrlist;

    char interface_name[MAX_ID_SIZE];
    char tmp[128];
    uint32_t interface_number = 0;
    char interface_class[4];
    char interface_subclass[4];
    char interface_protocol[4];

    SAH_TRACEZ_NOTICE(ME, "Get Interface %s information from sysfs", id);

    snprintf(tmp, sizeof(tmp), "%s:%s", device_name, id);
    if(strlen(tmp) >= MAX_ID_SIZE) {
        SAH_TRACEZ_ERROR(ME, "Interface ID too long: %zu", strlen(tmp));
        return ERR_ID_TOO_LONG;
    }

    strlcpy(interface_name, tmp, sizeof(interface_name));

    // Find the device
    device = sysfs_open_device("usb", interface_name);

    // Get device info list
    attrlist = sysfs_get_device_attributes(device);

    // Navigate the list
    if(attrlist != NULL) {
        struct sysfs_attribute* attr;
        dlist_for_each_data(attrlist, attr, struct sysfs_attribute) {
            if(strncmp(attr->name, "bInterfaceNumber", sizeof("bInterfaceNumber") - 1) == 0) {
                strlcpy(tmp, trim_str(attr->value), sizeof(tmp) - 1);
                interface_number = strtoul((const char*) tmp, (char**) NULL, 10);
            } else if(strncmp(attr->name, "bInterfaceClass", sizeof("bInterfaceClass") - 1) == 0) {
                strlcpy(interface_class, trim_str(attr->value), sizeof(interface_class) - 1);
            } else if(strncmp(attr->name, "bInterfaceSubClass", sizeof("bInterfaceSubClass") - 1) == 0) {
                strlcpy(interface_subclass, trim_str(attr->value), sizeof(interface_subclass) - 1);
            } else if(strncmp(attr->name, "bInterfaceProtocol", sizeof("bInterfaceProtocol") - 1) == 0) {
                strlcpy(interface_protocol, trim_str(attr->value), sizeof(interface_protocol) - 1);
            }
        }
    }

    sysfs_close_device(device);

    amxd_trans_t trans;
    amxd_trans_init(&trans);

    char* intf_path = amxd_object_get_path(intf, AMXD_OBJECT_INDEXED);
    when_null_trace(intf_path, exit, ERROR, "Problem getting interface path");

    amxd_trans_select_pathf(&trans, "%s.", intf_path);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_set_value(uint32_t, &trans, "InterfaceNumber", interface_number);
    amxd_trans_set_value(cstring_t, &trans, "InterfaceClass", interface_class);
    amxd_trans_set_value(cstring_t, &trans, "InterfaceSubClass", interface_subclass);
    amxd_trans_set_value(cstring_t, &trans, "InterfaceProtocol", interface_protocol);
    rv = amxd_trans_apply(&trans, get_dm());
    when_failed_trace(rv, exit, ERROR, "Problem applying data model transaction - %i", rv);

exit:
    free(intf_path);
    amxd_trans_clean(&trans);
    return rv;
}
