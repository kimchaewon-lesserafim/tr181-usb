
#include <string.h>

#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "device_list.h"
#include "helpers.h"

#define ME "usb-device-list" // TODO SMAES change tracezone names

static amxc_llist_t* usb_device_list = NULL;
static amxc_llist_t* allowed_usb_device_list = NULL;


static amxc_llist_t* get_list(device_type_t t) {
    amxc_llist_t* list = NULL;

    if(t == DEVICE) {
        list = usb_device_list;
    } else if(t == ALLOWED_DEVICE) {
        list = allowed_usb_device_list;
    }

    return list;
}

size_t usb_device_list_size(device_type_t t) {
    return amxc_llist_size(get_list(t));
}

void usb_device_list_init(device_type_t t) {
    amxc_llist_t* list = get_list(t);

    if(list == NULL) {
        if(t == DEVICE) {
            amxc_llist_new(&usb_device_list);
        } else if(t == ALLOWED_DEVICE) {
            amxc_llist_new(&allowed_usb_device_list);
        }
    }
}

void usb_device_list_clean(device_type_t t) {
    amxc_llist_t* list = get_list(t);
    when_false_trace(amxc_llist_size(list) == 0, exit, ERROR, "USB Device list should be emptied before cleaning it up.");

    if(t == DEVICE) {
        amxc_llist_delete(&usb_device_list, NULL);
        usb_device_list = NULL;
    } else if(t == ALLOWED_DEVICE) {
        amxc_llist_delete(&allowed_usb_device_list, NULL);
        allowed_usb_device_list = NULL;
    }

exit:
    return;
}

static void usb_device_list_delete_item(amxc_llist_it_t* it) {
    usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
    when_null(it, exit);
    amxc_llist_it_take(it);

    SAFE_DELETE(entry->alias);
    usb_device_clean(entry->device);
    SAFE_DELETE(entry->device);
    SAFE_DELETE(entry);

exit:
    return;
}

usb_device_list_entry_t* usb_device_list_find(device_type_t t, const char* alias) {
    usb_device_list_entry_t* ret_ptr = NULL;

    when_str_empty(alias, exit);
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        if(strcmp(alias, entry->alias) == 0) {
            ret_ptr = entry;
            break;
        }
    }

exit:
    return ret_ptr;
}

void usb_device_list_foreach(device_type_t t, usb_device_action_cb_t cb, void* priv) {
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        cb(t, entry, priv);
    }
}

int usb_device_list_delete(device_type_t t, const char* alias) {
    int retval = -1;

    when_str_empty(alias, exit);
    amxc_llist_for_each(it, get_list(t)) {
        usb_device_list_entry_t* entry = amxc_container_of(it, usb_device_list_entry_t, it);
        if(strcmp(alias, entry->alias) == 0) {
            usb_device_list_delete_item(it);
            retval = 0;
            break;
        }
    }

exit:
    return retval;
}

usb_device_list_entry_t* usb_device_list_add(device_type_t t, amxc_var_t* args) {
    amxc_llist_t* list = get_list(t);
    usb_device_list_entry_t* entry = NULL;
    const char* alias = NULL;

    when_true_trace(amxc_var_is_null(args), exit, ERROR, "The given args parameter is invalid");
    alias = GET_CHAR(args, "Alias");
    when_null_trace(alias, exit, ERROR, "bad input alias value");

    when_false_trace(usb_device_list_find(t, alias) == NULL, exit, ERROR, "there is already a USB Device struct in the list");

    entry = (usb_device_list_entry_t*) calloc(1, sizeof(usb_device_list_entry_t));
    when_null_trace(entry, exit, ERROR, "Failed to execute calloc");

    entry->alias = strdup(alias);
    entry->device = create_usb_device(t, args);

    amxc_llist_append(list, &(entry->it));

exit:
    return entry;
}

size_t usb_interface_list_size(usb_device_t* device) {
    return amxc_llist_size(device->interface_list);
}

void usb_interface_list_init(usb_device_t* device) {
    if(device->interface_list == NULL) {
        amxc_llist_new(&device->interface_list);
    }
}

void usb_interface_list_delete_item(amxc_llist_it_t* it) {
    usb_interface_list_entry_t* entry = amxc_container_of(it, usb_interface_list_entry_t, it);
    when_null(it, exit);
    amxc_llist_it_take(it);

    usb_device_interface_clean(&entry->interface);
    SAFE_DELETE(entry);

exit:
    return;
}

void usb_interface_list_clean(usb_device_t* device) {
    amxc_llist_for_each(it, device->interface_list) {
        usb_interface_list_delete_item(it);
    }

    when_false_trace(usb_interface_list_size(device) == 0, exit, ERROR, "USB Interface list should be emptied before cleaning it up.");

    amxc_llist_delete(&device->interface_list, NULL);

exit:
    return;
}

int usb_interface_list_delete(usb_device_t* device, usb_device_interface_t* interface) {
    return usb_interface_list_delete_by_values(device,
                                               interface->interface_class,
                                               interface->interface_subclass,
                                               interface->interface_protocol);
}

int usb_interface_list_delete_by_values(usb_device_t* device,
                                        const char* interface_class,
                                        const char* interface_subclass,
                                        const char* interface_protocol) {
    int retval = -1;

    when_null(device, exit);
    when_null(interface_class, exit);
    when_null(interface_protocol, exit);
    when_null(interface_subclass, exit);

    amxc_llist_for_each(it, device->interface_list) {
        usb_interface_list_entry_t* entry = amxc_container_of(it, usb_interface_list_entry_t, it);
        if(((strcmp(entry->interface.interface_class, interface_class) == 0) &&
            (strcmp(entry->interface.interface_protocol, interface_protocol) == 0) &&
            (strcmp(entry->interface.interface_subclass, interface_subclass) == 0))) {
            usb_interface_list_delete_item(it);
            retval = 0;
            break;
        }
    }

exit:
    return retval;
}

usb_interface_list_entry_t* usb_interface_list_find(usb_device_t* device, usb_device_interface_t* interface) {
    return usb_interface_list_find_by_values(device,
                                             interface->interface_class,
                                             interface->interface_subclass,
                                             interface->interface_protocol);
}

usb_interface_list_entry_t* usb_interface_list_find_by_values(usb_device_t* device,
                                                              const char* interface_class,
                                                              const char* interface_subclass,
                                                              const char* interface_protocol) {
    usb_interface_list_entry_t* ret_ptr = NULL;

    when_null(device, exit);
    when_null(interface_class, exit);
    when_null(interface_protocol, exit);
    when_null(interface_subclass, exit);

    amxc_llist_for_each(it, device->interface_list) {
        usb_interface_list_entry_t* entry = amxc_container_of(it, usb_interface_list_entry_t, it);
        if(((strcmp(entry->interface.interface_class, interface_class) == 0) &&
            (strcmp(entry->interface.interface_protocol, interface_protocol) == 0) &&
            (strcmp(entry->interface.interface_subclass, interface_subclass) == 0))) {
            ret_ptr = entry;
            break;
        }
    }

exit:
    return ret_ptr;
}

usb_interface_list_entry_t* usb_interface_list_add(usb_device_t* device, usb_device_interface_t* interface) {
    usb_interface_list_entry_t* entry = NULL;
    when_null(device, exit);
    when_false_trace(usb_interface_list_find(device, interface) == NULL, exit, ERROR, "there is already a USB Interface struct in the list");

    entry = (usb_interface_list_entry_t*) calloc(1, sizeof(usb_interface_list_entry_t));
    when_null_trace(entry, exit, ERROR, "Failed to execute calloc");

    entry->interface.interface_class = strdup(interface->interface_class);
    entry->interface.interface_subclass = strdup(interface->interface_subclass);
    entry->interface.interface_protocol = strdup(interface->interface_protocol);
    amxc_llist_append(device->interface_list, &(entry->it));

exit:
    return entry;
}

usb_interface_list_entry_t* usb_interface_list_add_by_parameters(usb_device_t* device, const amxc_var_t* const parameters) {
    usb_interface_list_entry_t* entry = NULL;
    char* intf_class = NULL;
    char* intf_subclass = NULL;
    char* intf_protocol = NULL;

    when_true_trace(amxc_var_is_null(parameters), exit, ERROR, "The given parameters parameter is invalid");

    intf_class = set_hex_value(GET_CHAR(parameters, "InterfaceClass"));
    intf_subclass = set_hex_value(GET_CHAR(parameters, "InterfaceSubClass"));
    intf_protocol = set_hex_value(GET_CHAR(parameters, "InterfaceProtocol"));
    when_false_trace(usb_interface_list_find_by_values(device, intf_class, intf_subclass, intf_protocol) == NULL, exit, ERROR, "there is already a USB Interface struct in the list");

    entry = (usb_interface_list_entry_t*) calloc(1, sizeof(usb_interface_list_entry_t));
    if(entry == NULL) {
        SAFE_DELETE(intf_class);
        SAFE_DELETE(intf_subclass);
        SAFE_DELETE(intf_protocol);
        SAH_TRACEZ_ERROR(ME, "Failed to execute calloc");
        goto exit;
    }

    entry->interface.interface_class = intf_class;
    entry->interface.interface_subclass = intf_subclass;
    entry->interface.interface_protocol = intf_protocol;
    amxc_llist_append(device->interface_list, &(entry->it));

exit:
    return entry;
}
