#ifndef __FILTER_DM_H__
#define __FILTER_DM_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>

void _usb_device_added(const char* const sig_name,
                       const amxc_var_t* const data,
                       void* const priv);

void _usb_device_changed(const char* const sig_name,
                         const amxc_var_t* const data,
                         void* const priv);

void _usb_device_removed(const char* const sig_name,
                         const amxc_var_t* const data,
                         void* const priv);

void _usb_device_interface_added(const char* const sig_name,
                                 const amxc_var_t* const data,
                                 void* const priv);

void _usb_device_interface_changed(const char* const sig_name,
                                   const amxc_var_t* const data,
                                   void* const priv);

void _usb_device_interface_removed(const char* const sig_name,
                                   const amxc_var_t* const data,
                                   void* const priv);

void _usb_allowed_device_added(const char* const sig_name,
                               const amxc_var_t* const data,
                               void* const priv);

void _usb_allowed_device_changed(const char* const sig_name,
                                 const amxc_var_t* const data,
                                 void* const priv);

void _usb_allowed_device_removed(const char* const sig_name,
                                 const amxc_var_t* const data,
                                 void* const priv);

#ifdef __cplusplus
}
#endif

#endif // __FILTER_DM_H__
