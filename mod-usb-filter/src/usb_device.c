#include "usb_device.h"
#include "helpers.h"

#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <string.h>

#define ME "usb-device"

void create_usb_device(usb_device_t* device, amxc_var_t* parameters) {

    when_null(device, exit);
    when_null(parameters, exit);

    device->device_class = set_hex_value(GET_CHAR(parameters, "DeviceClass"));
    device->device_subclass = set_hex_value(GET_CHAR(parameters, "DeviceSubClass"));
    device->device_protocol = set_hex_value(GET_CHAR(parameters, "DeviceProtocol"));
    device->product_id = set_hex_value(GET_CHAR(parameters, "ProductID"));
    device->vendor_id = set_hex_value(GET_CHAR(parameters, "VendorID"));
    device->interfaces = set_hex_value(GET_CHAR(parameters, "Interfaces"));
exit:
    return;
}

void usb_device_clean(usb_device_t* usb_device) {
    SAFE_DELETE(usb_device->device_class);
    SAFE_DELETE(usb_device->device_subclass);
    SAFE_DELETE(usb_device->device_protocol);
    SAFE_DELETE(usb_device->product_id);
    SAFE_DELETE(usb_device->vendor_id);
    SAFE_DELETE(usb_device->interfaces);
}

void usb_device_add_interface(usb_device_t* device, usb_device_interface_t* intf) {
    amxc_string_t intf_str;

    amxc_string_init(&intf_str, 0);

    when_null(device, exit);
    when_null(intf, exit);
    when_str_empty(intf->interface_class, exit);    // TODO SMAES needed?
    when_str_empty(intf->interface_subclass, exit); // TODO SMAES needed?
    when_str_empty(intf->interface_protocol, exit); // TODO SMAES needed?

    amxc_string_setf(&intf_str, "%s:%s:%s", intf->interface_class, intf->interface_subclass, intf->interface_protocol);
    if(!STR_EMPTY(device->interfaces)) {
        amxc_string_prependf(&intf_str, "%s,", device->interfaces);
    }

    SAFE_DELETE(device->interfaces);
    device->interfaces = amxc_string_take_buffer(&intf_str);

exit:
    amxc_string_clean(&intf_str);
}

void usb_device_change_interface(usb_device_t* device, usb_device_interface_t* old_intf, usb_device_interface_t* new_intf) {
    amxc_string_t current_interfaces_str;
    amxc_llist_t intf_list;

    amxc_string_init(&current_interfaces_str, 0);
    amxc_llist_init(&intf_list);

    when_null(device, exit);
    when_null(old_intf, exit);
    when_null(new_intf, exit);

    amxc_string_set(&current_interfaces_str, device->interfaces);
    amxc_string_split_to_llist(&current_interfaces_str, &intf_list, ':');
    amxc_llist_for_each(it, &intf_list) {
        amxc_string_t* interface = amxc_string_from_llist_it(it);
        usb_device_interface_t* intf = create_usb_device_interface(amxc_string_get(interface, 0));
        if(is_equal_interface(old_intf, intf)) {
            amxc_string_t new_interface_str;

            amxc_string_init(&new_interface_str, 0);
            amxc_string_setf(&new_interface_str, "%s:%s:%s", new_intf->interface_class, new_intf->interface_subclass, new_intf->interface_protocol);
            amxc_string_replace(&current_interfaces_str, amxc_string_get(interface, 0), amxc_string_get(&new_interface_str, 0), 1);
            amxc_string_clean(&new_interface_str);
            usb_device_interface_clean(intf);
            free(intf);
            break;
        }
        usb_device_interface_clean(intf);
        free(intf);
    }

exit:
    amxc_llist_clean(&intf_list, amxc_string_list_it_free);
    amxc_string_clean(&current_interfaces_str);
}

void usb_device_remove_interface(usb_device_t* device, usb_device_interface_t* old_intf) {
    amxc_string_t current_interfaces_str;
    amxc_llist_t intf_list;

    amxc_string_init(&current_interfaces_str, 0);
    amxc_llist_init(&intf_list);

    when_null(device, exit);
    when_null(old_intf, exit);

    amxc_string_set(&current_interfaces_str, device->interfaces);
    amxc_string_split_to_llist(&current_interfaces_str, &intf_list, ':');
    amxc_llist_for_each(it, &intf_list) {
        amxc_string_t* interface = amxc_string_from_llist_it(it);
        usb_device_interface_t* intf = create_usb_device_interface(amxc_string_get(interface, 0));
        if(is_equal_interface(old_intf, intf)) {
            amxc_string_replace(&current_interfaces_str, amxc_string_get(interface, 0), "", 1);
            usb_device_interface_clean(intf);
            free(intf);
            break;
        }
        usb_device_interface_clean(intf);
        free(intf);
    }

exit:
    amxc_llist_clean(&intf_list, amxc_string_list_it_free);
    amxc_string_clean(&current_interfaces_str);

}

usb_device_interface_t* create_usb_device_interface(const char* interface) {
    usb_device_interface_t* intf = NULL;

    intf = (usb_device_interface_t*) calloc(1, sizeof(usb_device_interface_t));
    when_null_trace(intf, exit, ERROR, "Failed to execute calloc");

    amxc_string_t intf_str;
    amxc_llist_t intf_list;
    amxc_string_t* str_part = NULL;

    amxc_string_init(&intf_str, 0);
    amxc_llist_init(&intf_list);

    amxc_string_set(&intf_str, interface);
    amxc_string_split_to_llist(&intf_str, &intf_list, ':');

    str_part = amxc_llist_size(&intf_list) > 0 ? amxc_string_from_llist_it(amxc_llist_get_at(&intf_list, 0)) : NULL;
    intf->interface_class = str_part == NULL ? strdup("") : strdup(amxc_string_get(str_part, 0));

    str_part = amxc_llist_size(&intf_list) > 1 ? amxc_string_from_llist_it(amxc_llist_get_at(&intf_list, 1)) : NULL;
    intf->interface_subclass = str_part == NULL ? strdup("") :  strdup(amxc_string_get(str_part, 0));

    str_part = amxc_llist_size(&intf_list) > 2 ? amxc_string_from_llist_it(amxc_llist_get_at(&intf_list, 2)) : NULL;
    intf->interface_protocol = str_part == NULL ? strdup("") :  strdup(amxc_string_get(str_part, 0));

exit:
    amxc_string_clean(&intf_str);
    amxc_llist_clean(&intf_list, amxc_string_list_it_free);
    return intf;
}

void usb_device_interface_clean(usb_device_interface_t* interface) {
    when_null(interface, exit);

    SAFE_DELETE(interface->interface_class);
    SAFE_DELETE(interface->interface_subclass);
    SAFE_DELETE(interface->interface_protocol);

exit:
    return;
}
