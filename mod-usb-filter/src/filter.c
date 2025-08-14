#include "filter.h"
#include "helpers.h"
#include "device_list.h"

#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <errno.h>
#include <string.h>

#define ME "filter"

#define USB_SYSFS_DEVICES_PATH "/sys/bus/usb/devices"
#define USB_SYSFS_AUTH_FILENAME "authorized"

static void change_authorized_file(usb_device_t* device) {
    FILE* fp = NULL;
    amxc_string_t filepath_str;
    const char* path = NULL;

    amxc_string_init(&filepath_str, 0);

    when_null(device, exit);
    when_false(device->type == DEVICE, exit);
    when_str_empty_trace(device->sysfs_id, exit, ERROR, "Invalid SysFsId value");

    amxc_string_setf(&filepath_str, USB_SYSFS_DEVICES_PATH "/%s/" USB_SYSFS_AUTH_FILENAME, device->sysfs_id);
    path = amxc_string_get(&filepath_str, 0);

    fp = fopen(path, "w");
    SAH_TRACEZ_ERROR(ME, "Writing %d to %s", device->authorized, path); // TODO SMAES CHANGE LVL
    when_null_trace(fp, exit, ERROR, "Could not open %s for writing. Error: %d (%s)", path, errno, strerror(errno));
    fprintf(fp, "%d", device->authorized);
    fclose(fp);

exit:
    amxc_string_clean(&filepath_str);
}

// Check if given Device is allowed or not based on AllowedDevice specified by private data
static int validate_device(device_type_t t, usb_device_list_entry_t* entry, void* priv) {
    int rv = -1;
    bool authorized = false;
    usb_device_t* allowed_device = NULL;
    usb_device_t* device = entry->device;
    SAH_TRACEZ_ERROR(ME, "SMAES: validate_device %s", device->sysfs_id);

    when_null(priv, exit);
    when_false(t == DEVICE, exit);
    allowed_device = (usb_device_t*) priv;
    when_null(allowed_device, exit);

    when_false_trace(allowed_device->enable, finish_validation, ERROR, "Allowed Device not enabled");                                                      // TODO SMAES: remove trace
    when_false_trace(is_valid_hex_number(allowed_device->device_class, device->device_class), finish_validation, ERROR, "DeviceClass not valid");          // TODO SMAES: remove trace
    when_false_trace(is_valid_hex_number(allowed_device->device_subclass, device->device_subclass), finish_validation, ERROR, "DeviceSubClass not valid"); // TODO SMAES: remove trace
    when_false_trace(is_valid_hex_number(allowed_device->device_protocol, device->device_protocol), finish_validation, ERROR, "DeviceProtocol not valid"); // TODO SMAES: remove trace
    when_false_trace(is_valid_hex_number(allowed_device->product_id, device->product_id), finish_validation, ERROR, "ProductID not valid");                // TODO SMAES: remove trace
    when_false_trace(is_valid_hex_number(allowed_device->vendor_id, device->vendor_id), finish_validation, ERROR, "VendorID not valid");                   // TODO SMAES: remove trace
    amxc_llist_for_each(it_allowed, allowed_device->interface_list) {
        usb_interface_list_entry_t* allowed_interface = amxc_container_of(it_allowed, usb_interface_list_entry_t, it);
        amxc_llist_for_each(it_device, device->interface_list) {
            usb_interface_list_entry_t* interface = amxc_container_of(it_device, usb_interface_list_entry_t, it);
            when_false_trace(is_valid_interface(&allowed_interface->interface, &interface->interface), finish_validation, ERROR, "Interface not valid");   // TODO SMAES: remove trace
        }
    }

    // All values are valid, authorize device
    authorized = true;

finish_validation:
    SAH_TRACEZ_ERROR(ME, "SMAES: Device %s auth=%d", device->sysfs_id, device->authorized);
    if(device->authorized != authorized) {
        device->authorized = authorized;
        change_authorized_file(device);
    }

exit:
    return rv;
}

// Called for all AllowedDevice instances.
// Loops over
//  - Specific Device when passed as private data
//  - All Device instances otherwise
// and allows or blocks accordingly
static int authorize_device(device_type_t t, usb_device_list_entry_t* allowed_device_entry, void* priv) {
    int rv = -1;
    SAH_TRACEZ_ERROR(ME, "SMAES: authorize_device");

    when_false(t == ALLOWED_DEVICE, exit);
    when_null(allowed_device_entry, exit);

    if(priv == NULL) {
        SAH_TRACEZ_ERROR(ME, "SMAES: Looping over all devices");
        usb_device_list_foreach(DEVICE, validate_device, (void*) allowed_device_entry->device);
    } else {
        usb_device_list_entry_t* device_to_be_authorized_entry = (usb_device_list_entry_t*) priv;
        SAH_TRACEZ_ERROR(ME, "SMAES: Validate specific device %s", device_to_be_authorized_entry->device->sysfs_id);
        validate_device(t, device_to_be_authorized_entry, (void*) allowed_device_entry);
    }

exit:
    return rv;
}

// Block Specified Device
static int block_device(device_type_t t, usb_device_list_entry_t* entry, UNUSED void* priv) {
    int rv = -1;

    when_false(t == DEVICE, exit);
    when_null(entry, exit);

    entry->device->authorized = false;

exit:
    return rv;
}

void authorize_devices_after_allowed_change(void) {
    SAH_TRACEZ_ERROR(ME, "SMAES: authorize_devices_after_allowed_change");
    if(usb_device_list_size(ALLOWED_DEVICE) > 0) {
        SAH_TRACEZ_ERROR(ME, "SMAES: Looping over allowed list...");
        // We have one or more whitelisted devices, validate all devices according to this list.
        usb_device_list_foreach(ALLOWED_DEVICE, authorize_device, NULL);
    } else {
        SAH_TRACEZ_ERROR(ME, "SMAES: Block all devices");
        // Whitelist is empty, all devices should be blocked.
        usb_device_list_foreach(DEVICE, block_device, NULL);
    }
}

void authorize_changed_device(usb_device_list_entry_t* entry) {
    when_null(entry, exit);
    when_false(entry->device->type == DEVICE, exit);

    usb_device_list_foreach(ALLOWED_DEVICE, authorize_device, (void*) entry);

exit:
    return;
}