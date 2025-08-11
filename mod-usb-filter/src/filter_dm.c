#include "filter_dm.h"
#include "usb_device_list.h"
#include "mod_usb_filter.h"
#include "helpers.h"

#include <amxc/amxc_macros.h>
#include <amxd/amxd_object.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <string.h>

#define ME "filter-dm"

static void device_changed(list_type_t t, const amxc_var_t* const data) {
    amxc_var_t* changed_parameters = NULL;
    amxd_object_t* object = NULL;
    usb_device_list_entry_t* entry = NULL;
    const char* alias = NULL;

    SAH_TRACEZ_ERROR(ME, "USB Allowed Device changed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    when_null(data, exit);
    object = amxd_dm_signal_get_object(get_dm(), data);
    when_null(object, exit);

    changed_parameters = GET_ARG(data, "parameters");
    when_null(changed_parameters, exit);

    alias = GET_CHAR(amxd_object_get_param_value(object, "Alias"), NULL);
    when_str_empty(alias, exit);

    entry = usb_device_list_find(t, alias);
    when_null(entry, exit);

    if(amxc_var_get_key(changed_parameters, "DeviceClass", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.device_class);
        entry->device.device_class = set_hex_value(GETP_CHAR(changed_parameters, "DeviceClass.to"));
    }
    if(amxc_var_get_key(changed_parameters, "DeviceSubClass", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.device_subclass);
        entry->device.device_subclass = set_hex_value(GETP_CHAR(changed_parameters, "DeviceSubClass.to"));
    }
    if(amxc_var_get_key(changed_parameters, "DeviceProtocol", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.device_protocol);
        entry->device.device_protocol = set_hex_value(GETP_CHAR(changed_parameters, "DeviceProtocol.to"));
    }
    if(amxc_var_get_key(changed_parameters, "ProductID", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.product_id);
        entry->device.product_id = set_hex_value(GETP_CHAR(changed_parameters, "ProductID.to"));
    }
    if(amxc_var_get_key(changed_parameters, "VendorID", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.vendor_id);
        entry->device.vendor_id = set_hex_value(GETP_CHAR(changed_parameters, "VendorID.to"));
    }
    if(amxc_var_get_key(changed_parameters, "Interfaces", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        SAFE_DELETE(entry->device.interfaces);
        entry->device.interfaces = set_hex_value(GETP_CHAR(changed_parameters, "Interfaces.to"));
    }

exit:
    return;
}

void _usb_device_added(UNUSED const char* const sig_name,
                       const amxc_var_t* const data,
                       UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Device added"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    when_null(data, exit);
    usb_device_list_add(DEVICE, GET_ARG(data, "parameters"));

exit:
    return;
}

void _usb_device_changed(UNUSED const char* const sig_name,
                         const amxc_var_t* const data,
                         UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Device changed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    device_changed(DEVICE, data);
}

void _usb_device_removed(UNUSED const char* const sig_name,
                         const amxc_var_t* const data,
                         UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Device removed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    usb_device_list_delete(DEVICE, GET_CHAR(GET_ARG(data, "parameters"), "Alias"));
}

void _usb_device_interface_added(UNUSED const char* const sig_name,
                                 const amxc_var_t* const data,
                                 UNUSED void* const priv) {
    amxd_object_t* object = NULL;
    amxd_object_t* device_obj = NULL;
    amxc_var_t* parameters = NULL;
    usb_device_list_entry_t* entry = NULL;
    usb_device_interface_t intf;
    const char* alias = NULL;

    SAH_TRACEZ_ERROR(ME, "USB Device Interface added"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    when_null(data, exit);
    object = amxd_dm_signal_get_object(get_dm(), data);
    when_null(object, exit);
    device_obj = amxd_object_findf(object, "^.^.^."); // Going from USB.USBHosts.Host.{i}.Device.{i}.Configuration.{i}.Interface. to USB.(...).Device.{i}.
    when_null(device_obj, exit);

    alias = GET_CHAR(amxd_object_get_param_value(device_obj, "Alias"), NULL);
    when_str_empty(alias, exit);

    entry = usb_device_list_find(DEVICE, alias);
    when_null(entry, exit);

    parameters = GET_ARG(data, "parameters");
    when_null(parameters, exit);
    intf.interface_class = set_hex_value(GET_CHAR(parameters, "InterfaceClass"));
    intf.interface_subclass = set_hex_value(GET_CHAR(parameters, "InterfaceSubClass"));
    intf.interface_protocol = set_hex_value(GET_CHAR(parameters, "InterfaceProtocol"));

    usb_device_add_interface(&entry->device, &intf);
    usb_device_interface_clean(&intf);

exit:
    return;
}

void _usb_device_interface_changed(UNUSED const char* const sig_name,
                                   const amxc_var_t* const data,
                                   UNUSED void* const priv) {
    amxd_object_t* object = NULL;
    amxd_object_t* device_obj = NULL;
    amxc_var_t new_params;
    usb_device_list_entry_t* entry = NULL;
    usb_device_interface_t old_intf;
    usb_device_interface_t new_intf;
    const char* alias = NULL;
    amxc_var_t* changed_parameters = NULL;

    amxc_var_init(&new_params);

    SAH_TRACEZ_ERROR(ME, "USB Device Interface changed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    when_null(data, exit);

    changed_parameters = GET_ARG(data, "parameters");
    when_null(changed_parameters, exit);

    object = amxd_dm_signal_get_object(get_dm(), data);
    when_null(object, exit);
    device_obj = amxd_object_findf(object, "^.^.^.^."); // Going from USB.USBHosts.Host.{i}.Device.{i}.Configuration.{i}.Interface.{i}. to USB.(...).Device.{i}.
    when_null(device_obj, exit);

    alias = GET_CHAR(amxd_object_get_param_value(device_obj, "Alias"), NULL);
    when_str_empty(alias, exit);

    entry = usb_device_list_find(DEVICE, alias);
    when_null(entry, exit);

    amxd_object_get_params(object, &new_params, amxd_dm_access_protected);
    new_intf.interface_class = set_hex_value(GET_CHAR(&new_params, "InterfaceClass"));
    new_intf.interface_subclass = set_hex_value(GET_CHAR(&new_params, "InterfaceSubClass"));
    new_intf.interface_protocol = set_hex_value(GET_CHAR(&new_params, "InterfaceProtocol"));

    // Copy new values in old_intf
    if(amxc_var_get_key(changed_parameters, "InterfaceClass", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        old_intf.interface_class = set_hex_value(GETP_CHAR(changed_parameters, "InterfaceClass.from"));
    } else {
        old_intf.interface_class = strdup(new_intf.interface_class);
    }
    if(amxc_var_get_key(changed_parameters, "InterfaceProtocol", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        old_intf.interface_protocol = set_hex_value(GETP_CHAR(changed_parameters, "InterfaceProtocol.from"));
    } else {
        old_intf.interface_protocol = strdup(new_intf.interface_protocol);
    }
    if(amxc_var_get_key(changed_parameters, "InterfaceSubClass", AMXC_VAR_FLAG_DEFAULT) != NULL) {
        old_intf.interface_subclass = set_hex_value(GETP_CHAR(changed_parameters, "InterfaceSubClass.from"));
    } else {
        old_intf.interface_subclass = strdup(new_intf.interface_subclass);
    }

    usb_device_change_interface(&entry->device, &old_intf, &new_intf);
    usb_device_interface_clean(&old_intf);
    usb_device_interface_clean(&new_intf);
exit:
    amxc_var_clean(&new_params);
    return;
}

void _usb_device_interface_removed(UNUSED const char* const sig_name,
                                   const amxc_var_t* const data,
                                   UNUSED void* const priv) {
    amxd_object_t* object = NULL;
    amxd_object_t* device_obj = NULL;
    usb_device_list_entry_t* entry = NULL;
    usb_device_interface_t old_intf;
    const char* alias = NULL;
    amxc_var_t* parameters = NULL;

    SAH_TRACEZ_ERROR(ME, "USB Device Interface removed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);
    // 2025 Aug  8 09:47:37 prplOS tr181-usb: {
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     eobject = "USB.USBHosts.Host.[usb-Host-2].Device.[1].Configuration.[1].Interface.",
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     index = 5,
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     keys = {
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:         InterfaceNumber = 4
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     },
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     name = "5",
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     object = "USB.USBHosts.Host.usb-Host-2.Device.1.Configuration.1.Interface.",
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     parameters = {
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:         InterfaceClass = "ff",
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:         InterfaceNumber = 4,
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:         InterfaceProtocol = "ff",
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:         InterfaceSubClass = "ff"
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     },
    // 2025 Aug  8 09:47:37 prplOS tr181-usb:     path = "USB.USBHosts.Host.2.Device.1.Configuration.1.Interface."
    // 2025 Aug  8 09:47:37 prplOS tr181-usb: }

    when_null(data, exit);

    parameters = GET_ARG(data, "parameters");
    when_null(parameters, exit);

    object = amxd_dm_signal_get_object(get_dm(), data);
    when_null(object, exit);
    device_obj = amxd_object_findf(object, "^.^.^."); // Going from USB.USBHosts.Host.{i}.Device.{i}.Configuration.{i}.Interface. to USB.(...).Device.{i}.
    when_null(device_obj, exit);

    alias = GET_CHAR(amxd_object_get_param_value(device_obj, "Alias"), NULL);
    when_str_empty(alias, exit);

    entry = usb_device_list_find(DEVICE, alias);
    when_null(entry, exit);

    old_intf.interface_class = set_hex_value(GET_CHAR(parameters, "InterfaceClass.from"));
    old_intf.interface_protocol = set_hex_value(GET_CHAR(parameters, "InterfaceProtocol.from"));
    old_intf.interface_subclass = set_hex_value(GET_CHAR(parameters, "InterfaceSubClass.from"));

    usb_device_remove_interface(&entry->device, &old_intf);
    usb_device_interface_clean(&old_intf);

exit:
    return;
}

void _usb_allowed_device_added(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Allowed Device added"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    when_null(data, exit);
    usb_device_list_add(ALLOWED_DEVICE, GET_ARG(data, "parameters"));

exit:
    return;
}

void _usb_allowed_device_changed(UNUSED const char* const sig_name,
                                 const amxc_var_t* const data,
                                 UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Allowed Device changed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);

    device_changed(ALLOWED_DEVICE, data);
}

void _usb_allowed_device_removed(UNUSED const char* const sig_name,
                                 const amxc_var_t* const data,
                                 UNUSED void* const priv) {
    SAH_TRACEZ_ERROR(ME, "USB Allowed Device removed"); // TODO SMAES CHANGE LVL
    amxc_var_log(data);
    usb_device_list_delete(ALLOWED_DEVICE, GET_CHAR(GET_ARG(data, "parameters"), "Alias"));
}
