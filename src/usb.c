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
#include "usb.h"
#include "usb-dm.h"

#define ME "usb"

#define ODL_DEFAULTS "include '${odl.dm-defaults}';"

// Structure to hold application context
typedef struct {
    amxd_dm_t* data_model;
    amxo_parser_t* parser;
} app_context_t;

static app_context_t app_ctx;
static amxp_subproc_t* usbscan_proc = NULL;

// Function to get the data model
amxd_dm_t* get_dm(void) {
    return app_ctx.data_model;
}

/**
 * @brief Initializes the application.
 *
 * @param data_model The data model.
 * @param parser The parser.
 * @return int The status of the operation.
 */
static int initialize_app(amxd_dm_t* data_model, amxo_parser_t* parser) {
    int ret = -1;
    if((data_model == NULL) || (parser == NULL)) {
        return ret;
    }
    memset(&app_ctx, 0, sizeof(app_ctx));
    app_ctx.data_model = data_model;
    app_ctx.parser = parser;
    amxo_parser_parse_string(parser, ODL_DEFAULTS, amxd_dm_get_root(data_model));
    // Scan available USB devices in filesystem to contruct data model
    amxp_subproc_new(&usbscan_proc);
    ret = amxp_subproc_start(usbscan_proc, (char*) "trigger-usb-events", NULL);
    if(ret == 0) {
        SAH_TRACEZ_INFO(ME, "trigger-usb-events has successfuly started (pid[%d])", amxp_subproc_get_pid(usbscan_proc));
    } else {
        SAH_TRACEZ_ERROR(ME, "Couldn't start trigger-usb-events (%d)", ret);
    }
    return ret;
}

/**
 * @brief Cleans up the application.
 *
 * @return int The status of the operation.
 */
static int cleanup_app(void) {
    app_ctx.data_model = NULL;
    app_ctx.parser = NULL;
    if(usbscan_proc != NULL) {
        if(usbscan_proc->is_running) {
            amxp_subproc_kill(usbscan_proc, SIGKILL);
        }
        amxp_subproc_delete(&usbscan_proc);
    }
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
