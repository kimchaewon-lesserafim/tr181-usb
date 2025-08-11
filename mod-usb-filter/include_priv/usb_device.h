#ifndef __USB_DEVICE_H__
#define __USB_DEVICE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>

typedef struct usb_device {
    char* device_class;
    char* device_subclass;
    char* device_protocol;
    char* product_id;
    char* vendor_id;
    char* interfaces;
} usb_device_t;

typedef struct usb_device_interface {
    char* interface_class;
    char* interface_protocol;
    char* interface_subclass;
} usb_device_interface_t;

void create_usb_device(usb_device_t* device, amxc_var_t* parameters);
void usb_device_clean(usb_device_t* usb_device);

usb_device_interface_t* create_usb_device_interface(const char* interface);
void usb_device_interface_clean(usb_device_interface_t* interface);

void usb_device_add_interface(usb_device_t* device, usb_device_interface_t* intf);
void usb_device_change_interface(usb_device_t* device, usb_device_interface_t* old_intf, usb_device_interface_t* new_intf);
void usb_device_remove_interface(usb_device_t* device, usb_device_interface_t* old_intf);

#ifdef __cplusplus
}
#endif

#endif // __USB_DEVICE_H__
