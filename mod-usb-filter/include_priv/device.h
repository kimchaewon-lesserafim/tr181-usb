#ifndef __USB_DEVICE_H__
#define __USB_DEVICE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>

typedef enum _device_type {
    DEVICE,
    ALLOWED_DEVICE,
} device_type_t;

typedef struct usb_device {
    char* device_class;
    char* device_subclass;
    char* device_protocol;
    char* product_id;
    char* vendor_id;
    amxc_llist_t* interface_list;
    device_type_t type;

    // AllowedDevice specific
    bool enable;

    // Device specific
    bool authorized;
    char* sysfs_id;
} usb_device_t;

typedef struct usb_device_interface {
    char* interface_class;
    char* interface_protocol;
    char* interface_subclass;
} usb_device_interface_t;

usb_device_t* create_usb_device(device_type_t t, amxc_var_t* args);
void usb_device_clean(usb_device_t* usb_device);

usb_device_interface_t create_usb_device_interface(const char* interface);
void usb_device_interface_clean(usb_device_interface_t* interface);

void usb_device_change_interface(usb_device_t* device, usb_device_interface_t* old_intf, const amxc_var_t* const new_parameters);

#ifdef __cplusplus
}
#endif

#endif // __USB_DEVICE_H__
