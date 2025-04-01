/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: 2025 Sagemcom
**
** This code is subject to the terms of the BSD+Patent license.
**
** See LICENSE file for more details.
**
****************************************************************************/
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <linux/version.h>

#include "usb.h"
#include "usb-dm.h"

#define ME "usb"

#define ODL_DEFAULTS "include '${odl.dm-defaults}';"

enum {
    USB_BLOCK,
    USB_TTY,
    USB_PRINTER,
    USB_UNKNOWN
};

// Structure to hold application context
typedef struct {
    amxd_dm_t* data_model;
    amxo_parser_t* parser;
} app_context_t;

static app_context_t app_ctx;

// Function to get the data model
amxd_dm_t* get_dm(void) {
    return app_ctx.data_model;
}

static const char* get_device_sysfs_id(char* sysfs) {
    char* ptr, * ptr2, * sysfs_id = NULL;

    if(sysfs == NULL) {
        return sysfs_id;
    }

    if((ptr = strstr(sysfs, "usb")) != NULL) {
        ptr2 = strchr(ptr, '/');

        if(ptr2 == NULL) {
            SAH_TRACEZ_ERROR(ME, "Failed parsing %s", sysfs);
            return sysfs_id;
        }

        ptr2++;
        ptr = strchr(ptr2, ':');
        if(ptr == NULL) {
            SAH_TRACEZ_ERROR(ME, "Failed parsing %s", sysfs);
            return sysfs_id;
        }

        *ptr = '\0';
        ptr = strrchr(ptr2, '/');
        ptr++;

        if(strlen(ptr) >= 64) {
            SAH_TRACEZ_ERROR(ME, "Sysfs name too large");
            return sysfs_id;
        }
        sysfs_id = ptr;

    } else if((ptr = strstr(sysfs, "ahci")) != NULL) {
        /* PATH in the form : PHYSDEVPATH=/devices/platform/ahci/host0/target0:0:0/0:0:0:0 */
        /* At the block end, ptr2 should point to "0:0:0:0" */
        ptr2 = strrchr(ptr, '/');
        if(ptr2 == NULL) {
            SAH_TRACEZ_ERROR(ME, "Failed parsing %s", sysfs);
            return sysfs_id;
        }

        ptr2++;
        if(strlen(ptr2) >= 64) {
            SAH_TRACEZ_ERROR(ME, "Sysfs name too large");
            return sysfs_id;
        }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 4, 0)
        /* case seen in kernel 3.4 */
        /* DEVPATH=/devices/platform/strict-ahci.0/ata1/host0/target0:0:0/0:0:0:0/block/sdb */
        if(ptr2[0] == 's') {
            char* start;
            start = strstr(ptr, "target");
            if(start) {
                start = strchr(start, '/');
                if(start) {
                    ptr2 = start + 1;
                    ptr = strchr(ptr2, '/');
                    *ptr = 0;
                }
            }
        }
#endif

        sysfs_id = ptr2;
    } else {
        SAH_TRACEZ_ERROR(ME, "Sysfs name does not contain \"usb\" nor \"ahci\"");
    }
    return sysfs_id;
}

static void extract_usb_devices_info(const char* device_path) {
    DIR* dir = opendir(device_path);
    if(!dir) {
        SAH_TRACEZ_ERROR(ME, "Failed to open %s error: %s", device_path, strerror(errno));
        return;
    }

    struct dirent* entry;
    while((entry = readdir(dir)) != NULL) {
        if((entry->d_type == DT_DIR) && (entry->d_name[0] != '.')) {
            char sub_path[700];
            snprintf(sub_path, sizeof(sub_path), "%s/%s", device_path, entry->d_name);

            // Recursively search for supported usb type directories
            int usb_type = USB_UNKNOWN;
            if(strstr(sub_path, "block")) {
                usb_type = USB_BLOCK;
            } else if(strstr(sub_path, "tty")) {
                usb_type = USB_TTY;
            } else if(strstr(sub_path, "usb/lp")) {
                usb_type = USB_PRINTER;
            } else if(strstr(sub_path, "usblp")) {
                usb_type = USB_PRINTER;
            }
            if(usb_type != USB_UNKNOWN) {
                DIR* block_dir = opendir(sub_path);
                if(block_dir) {
                    struct dirent* block_entry;
                    while((block_entry = readdir(block_dir)) != NULL) {
                        if((block_entry->d_type == DT_DIR) && (block_entry->d_name[0] != '.')) {
                            char device_name[256];
                            char device_sysfs_id[256];
                            snprintf(device_name, sizeof(device_name), "%s", block_entry->d_name);
                            snprintf(device_sysfs_id, sizeof(device_sysfs_id), "%s", get_device_sysfs_id(sub_path));

                            SAH_TRACEZ_NOTICE(ME, "  Device Name: %s", device_name);
                            SAH_TRACEZ_NOTICE(ME, "  Device Sysfs ID: %s", device_sysfs_id);
                            switch(usb_type) {
                            case USB_BLOCK: add_disk(device_name, device_sysfs_id);
                                break;
                            case USB_TTY:   add_tty(device_name, device_sysfs_id);
                                break;
                            case USB_PRINTER: add_printer(device_name, device_sysfs_id);
                                break;
                            default:
                                break;
                            }
                        }
                    }
                    closedir(block_dir);
                }
            } else {
                // Recursively search subdirectories
                extract_usb_devices_info(sub_path);
            }
        }
    }
    closedir(dir);
}

static int process_usb_host_path(const char* host_path) {
    char busnum_path[310];
    char usbversion_path[310];
    char busnum[16];
    char usbversion[16];
    char usbtype[16];
    char sub_path[600];
    FILE* file;
    int rv = -1;

    snprintf(busnum_path, sizeof(busnum_path), "%s/busnum", host_path);
    snprintf(usbversion_path, sizeof(usbversion_path), "%s/version", host_path);

    file = fopen(busnum_path, "r");
    if(!file) {
        return rv;
    }
    if(!fgets(busnum, sizeof(busnum), file)) {
        fclose(file);
        return rv;
    }
    fclose(file);

    file = fopen(usbversion_path, "r");
    if(!file) {
        return rv;
    }
    if(!fgets(usbversion, sizeof(usbversion), file)) {
        fclose(file);
        return rv;
    }
    snprintf(usbversion, sizeof(usbversion), "%s", trim_str(usbversion));
    fclose(file);

    // Extract the USB host identifier (e.g., usb2/2-1)
    const char* usb_device_id = strrchr(host_path, '/');
    if(!usb_device_id) {
        strlcpy(usbtype, "Unknown", sizeof(usbtype));
        return rv;
    }
    usb_device_id++;  // Skip the '/'

    // Search for the corresponding path in /sys/devices/platform/ubus-bus/*
    DIR* platform_dir = opendir("/sys/devices/platform/ubus-bus");
    if(!platform_dir) {
        SAH_TRACEZ_ERROR(ME, "Failed to open /sys/devices/platform/ubus-bus error: %s", strerror(errno));
        strlcpy(usbtype, "Unknown", sizeof(usbtype));
        return rv;
    }

    struct dirent* platform_entry;
    while((platform_entry = readdir(platform_dir)) != NULL) {
        if((platform_entry->d_type == DT_DIR) && (platform_entry->d_name[0] != '.')) {
            char specific_path[300];
            snprintf(specific_path, sizeof(specific_path), "/sys/devices/platform/ubus-bus/%s", platform_entry->d_name);
            // Check subdirectories
            DIR* subdir = opendir(specific_path);
            if(subdir) {
                struct dirent* sub_entry;
                while((sub_entry = readdir(subdir)) != NULL) {
                    if((sub_entry->d_type == DT_DIR) && (sub_entry->d_name[0] != '.')) {
                        snprintf(sub_path, sizeof(sub_path), "%s/%s/%s", specific_path, sub_entry->d_name, usb_device_id);

                        if(access(sub_path, F_OK) == 0) {
                            if(strstr(sub_path, "ohci")) {
                                strlcpy(usbtype, "OHCI", sizeof(usbtype));
                            } else if(strstr(sub_path, "uhci")) {
                                strlcpy(usbtype, "UHCI", sizeof(usbtype));
                            } else if(strstr(sub_path, "ehci")) {
                                strlcpy(usbtype, "EHCI", sizeof(usbtype));
                            } else if(strstr(sub_path, "xhci")) {
                                strlcpy(usbtype, "xHCI", sizeof(usbtype));
                            } else {
                                strlcpy(usbtype, "Unknown", sizeof(usbtype));
                            }
                            closedir(subdir);
                            closedir(platform_dir);
                            goto found;
                        }
                    }
                }
                closedir(subdir);
            }
        }
    }
    closedir(platform_dir);
    strlcpy(usbtype, "Unknown", sizeof(usbtype));
found:
    SAH_TRACEZ_NOTICE(ME, "  BUSNUM=%s", busnum);
    SAH_TRACEZ_NOTICE(ME, "  USBVERSION=%s", usbversion);
    SAH_TRACEZ_NOTICE(ME, "  USBTYPE=%s", usbtype);
    add_host(busnum, usbversion, usbtype);
    extract_usb_devices_info(sub_path);
    rv = 0;
    return rv;
}

static int scan_usb_hosts(void) {
    DIR* dir;
    struct dirent* entry;
    struct stat statbuf;

    dir = opendir("/sys/bus/usb/devices");
    if(!dir) {
        SAH_TRACEZ_ERROR(ME, "Failed to open /sys/bus/usb/devices error: %s", strerror(errno));
        return 1;
    }

    while((entry = readdir(dir)) != NULL) {
        char host_path[300];
        snprintf(host_path, sizeof(host_path), "/sys/bus/usb/devices/%s", entry->d_name);

        if((stat(host_path, &statbuf) == 0) && S_ISDIR(statbuf.st_mode) && (entry->d_name[0] != '.')) {
            process_usb_host_path(host_path);
        }
    }

    closedir(dir);
    return 0;
}

/**
 * @brief Initializes the application.
 *
 * @param data_model The data model.
 * @param parser The parser.
 * @return int The status of the operation.
 */
static int initialize_app(amxd_dm_t* data_model, amxo_parser_t* parser) {
    if((data_model == NULL) || (parser == NULL)) {
        return -1;                                       // Add null check
    }
    memset(&app_ctx, 0, sizeof(app_ctx));
    app_ctx.data_model = data_model;
    app_ctx.parser = parser;
    amxo_parser_parse_string(parser, ODL_DEFAULTS, amxd_dm_get_root(data_model));
    scan_usb_hosts();
    return 0;
}

/**
 * @brief Cleans up the application.
 *
 * @return int The status of the operation.
 */
static int cleanup_app(void) {
    app_ctx.data_model = NULL;
    app_ctx.parser = NULL;
    return 0;
}

/**
 * @brief Main entry point for the application.
 *
 * @param reason The reason for the call.
 * @param dm The data model.
 * @param parser The parser.
 * @return int The status of the operation.
 */
int _main(int reason, amxd_dm_t* dm, amxo_parser_t* parser) {
    int retval = 0;
    switch(reason) {
    case AMXO_START:
        SAH_TRACEZ_NOTICE(ME, "entrypoint - start");
        retval = initialize_app(dm, parser);
        break;

    case AMXO_STOP:
        SAH_TRACEZ_NOTICE(ME, "entrypoint - stop");
        retval = cleanup_app();
        break;
    }

    return retval;
}
