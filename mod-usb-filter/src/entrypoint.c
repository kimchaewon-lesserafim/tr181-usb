#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "mod_usb_filter.h"
#include "device_list.h"

#define ME "usb-filter"

static amxd_dm_t* data_model;

// Function to get the data model
amxd_dm_t* get_dm(void) {
    return data_model;
}

static int remove_entry(device_type_t t, usb_device_list_entry_t* entry, UNUSED void* priv) { // TODO SMAES change
    int rv = -1;

    when_null(entry, exit);
    rv = usb_device_list_delete(t, entry->alias);
    entry = NULL; // freed in usb_device_list_delete

exit:
    return rv;
}

int _filter_main(int reason,
                 UNUSED amxd_dm_t* dm,
                 UNUSED amxo_parser_t* parser) {
    int retval = 0;
    SAH_TRACEZ_ERROR(ME, "SMAES: filter_main reason=%d", reason);
    switch(reason) {
    case 0:
        usb_device_list_init(DEVICE);
        usb_device_list_init(ALLOWED_DEVICE);
        data_model = dm;
        break;
    case 1:
        usb_device_list_foreach(DEVICE, remove_entry, NULL);
        usb_device_list_foreach(ALLOWED_DEVICE, remove_entry, NULL);
        usb_device_list_clean(DEVICE);
        usb_device_list_clean(ALLOWED_DEVICE);
        break;
    }

    return retval;
}