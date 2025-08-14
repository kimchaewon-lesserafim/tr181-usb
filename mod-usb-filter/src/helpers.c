#include "helpers.h"

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <ctype.h>
#include <string.h>

#define ME "helpers"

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

char* int_to_hex_value(uint32_t i) {
    char* result = NULL;
    char buffer[5];

    when_true(i > 0xFFFF, exit);
    when_false(sprintf(buffer, "%X", i) > 0, exit);
    result = set_hex_value(buffer);

exit:
    if(result == NULL) {
        result = strdup("");
    }

    return result;
}

bool is_valid_hex_number(char* allowed_str, char* value) {
    bool valid = false;
    size_t i = 0;

    when_null(allowed_str, exit);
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

    when_null_trace(allowed_intf, exit, ERROR, "AllowedIntf NULL");
    when_null_trace(value, exit, ERROR, "Value NULL");

    SAH_TRACEZ_ERROR(ME, "SMAES: is_valid_interface interface_class %s ?= %s", allowed_intf->interface_class, value->interface_class);
    SAH_TRACEZ_ERROR(ME, "SMAES: is_valid_interface interface_subclass %s ?= %s", allowed_intf->interface_subclass, value->interface_subclass);
    SAH_TRACEZ_ERROR(ME, "SMAES: is_valid_interface interface_protocol %s ?= %s", allowed_intf->interface_protocol, value->interface_protocol);

    when_false_trace(is_valid_hex_number(allowed_intf->interface_class, value->interface_class), exit, ERROR, "InterfaceClass not valid");          // TODO SMAES: remove trace);
    when_false_trace(is_valid_hex_number(allowed_intf->interface_subclass, value->interface_subclass), exit, ERROR, "InterfaceSubClass not valid"); // TODO SMAES: remove trace);

    valid = is_valid_hex_number(allowed_intf->interface_protocol, value->interface_protocol);
    if(!valid) {
        SAH_TRACEZ_ERROR(ME, "InterfaceProtocol not valid");
    }

exit:
    return valid;
}
