#ifndef __FILTER_H__
#define __FILTER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "device_list.h"

void authorize_devices_after_allowed_change(void);
void authorize_changed_device(usb_device_list_entry_t* entry);

#ifdef __cplusplus
}
#endif

#endif // __FILTER_H__
