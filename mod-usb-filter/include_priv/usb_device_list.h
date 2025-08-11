#ifndef __USB_DEVICE_LIST_H__
#define __USB_DEVICE_LIST_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "usb_device.h"

typedef enum _list_type {
    DEVICE,
    ALLOWED_DEVICE,
} list_type_t;

typedef struct usb_device_list_entry {
    char* alias;
    usb_device_t device;

    amxc_llist_it_t it;
} usb_device_list_entry_t;

typedef int (* usb_device_action_cb_t) (list_type_t t, usb_device_list_entry_t* entry);

size_t usb_device_list_size(list_type_t t);
void usb_device_list_init(list_type_t t);
void usb_device_list_clean(list_type_t t);
int usb_device_list_delete(list_type_t t, const char* alias);
usb_device_list_entry_t* usb_device_list_find(list_type_t t, const char* alias);
usb_device_list_entry_t* usb_device_list_add(list_type_t t, amxc_var_t* args);
void usb_device_list_foreach(list_type_t t, usb_device_action_cb_t cb);

#ifdef __cplusplus
}
#endif

#endif // __USB_DEVICE_LIST_H__
