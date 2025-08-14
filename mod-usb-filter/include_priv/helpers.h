#ifndef __HELPERS_H__
#define __HELPERS_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "device.h"

#include <stdbool.h>

#define SAFE_DELETE(x) free(x); x = NULL;
#define STR_EMPTY(x) (((x) == NULL) || ((x)[0] == '\0'))

char* set_hex_value(const char* src);
char* int_to_hex_value(uint32_t i);

bool is_valid_hex_number(char* allowed_str, char* value);

bool is_valid_interface(usb_device_interface_t* allowed_intf, usb_device_interface_t* value);

#ifdef __cplusplus
}
#endif

#endif // __HELPERS_H__
