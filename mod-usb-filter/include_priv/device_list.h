#ifndef __USB_DEVICE_LIST_H__
#define __USB_DEVICE_LIST_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "device.h"

typedef struct usb_device_list_entry {
    char* alias;
    usb_device_t* device;

    amxc_llist_it_t it;
} usb_device_list_entry_t;

typedef int (* usb_device_action_cb_t) (device_type_t t, usb_device_list_entry_t* entry, void* priv);

size_t usb_device_list_size(device_type_t t);
void usb_device_list_init(device_type_t t);
void usb_device_list_clean(device_type_t t);
int usb_device_list_delete(device_type_t t, const char* alias);
usb_device_list_entry_t* usb_device_list_find(device_type_t t, const char* alias);
usb_device_list_entry_t* usb_device_list_add(device_type_t t, amxc_var_t* args);
void usb_device_list_foreach(device_type_t t, usb_device_action_cb_t cb, void* priv);

typedef struct usb_interface_list_entry {
    usb_device_interface_t interface;
    amxc_llist_it_t it;
} usb_interface_list_entry_t;

typedef int (* usb_interface_action_cb_t) (usb_device_t* device, usb_interface_list_entry_t* entry);

size_t usb_interface_list_size(usb_device_t* device);
void usb_interface_list_init(usb_device_t* device);
void usb_interface_list_delete_item(amxc_llist_it_t* it);
void usb_interface_list_clean(usb_device_t* device);
int usb_interface_list_delete(usb_device_t* device, usb_device_interface_t* interface);
int usb_interface_list_delete_by_values(usb_device_t* device,
                                        const char* interface_class,
                                        const char* interface_subclass,
                                        const char* interface_protocol);
usb_interface_list_entry_t* usb_interface_list_find(usb_device_t* device, usb_device_interface_t* interface);
usb_interface_list_entry_t* usb_interface_list_find_by_values(usb_device_t* device,
                                                              const char* interface_class,
                                                              const char* interface_protocol,
                                                              const char* interface_subclass);
usb_interface_list_entry_t* usb_interface_list_add(usb_device_t* device, usb_device_interface_t* interface);
usb_interface_list_entry_t* usb_interface_list_add_by_parameters(usb_device_t* device, const amxc_var_t* const args);

#ifdef __cplusplus
}
#endif

#endif // __USB_DEVICE_LIST_H__
