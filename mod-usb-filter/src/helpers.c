#include "helpers.h"

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>

#include <ctype.h>
#include <string.h>

char* set_hex_value(const char* src) {
    amxc_string_t value;
    char* result = NULL;

    amxc_string_init(&value, 0);

    when_null(src, exit);

    amxc_string_set(&value, src);

    amxc_string_replace(&value, "0x", "", UINT32_MAX);
    amxc_string_replace(&value, "0X", "", UINT32_MAX);
    result = amxc_string_take_buffer(&value);

exit:
    if(result == NULL) {
        result = strdup("");
    }

    amxc_string_clean(&value);
    return result;
}

bool is_valid_hex_number(char* allowed_str, char* value) {
    bool valid = false;
    size_t i = 0;

    when_str_empty_status(allowed_str, exit, valid = true);
    when_true_status(strcmp(allowed_str, "*") == 0, exit, valid = true);
    when_true_status(strcmp(allowed_str, value) == 0, exit, valid = true);

    // TODO SMAES: Assume strings should be equal length ?
    when_true(strlen(allowed_str) != strlen(value), exit);

    for(i = 0; i < strlen(allowed_str); i++) {
        when_true(allowed_str[i] != '*' && (tolower(allowed_str[i]) != tolower(value[i])), exit);
    }

    valid = true;

exit:
    return valid;
}

bool is_valid_interface(usb_device_interface_t* allowed_intf, usb_device_interface_t* value) {
    bool valid = false;

    when_false(is_valid_hex_number(allowed_intf->interface_class, value->interface_class), exit);
    when_false(is_valid_hex_number(allowed_intf->interface_subclass, value->interface_subclass), exit);

    valid = is_valid_hex_number(allowed_intf->interface_protocol, value->interface_protocol);

exit:
    return valid;
}

bool is_equal_interface(usb_device_interface_t* intf1, usb_device_interface_t* intf2) {
    bool equal = false;

    when_true_status(intf1 == NULL && intf2 == NULL, exit, equal = true);

    equal = (intf1->interface_class == intf2->interface_class &&
             intf1->interface_subclass == intf2->interface_subclass &&
             intf1->interface_protocol == intf2->interface_protocol);

exit:
    return equal;
}