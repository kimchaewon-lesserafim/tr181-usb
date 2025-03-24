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
    if((data_model == NULL) || (parser == NULL)) {
        return -1;                                       // Add null check
    }
    memset(&app_ctx, 0, sizeof(app_ctx));
    app_ctx.data_model = data_model;
    app_ctx.parser = parser;
    amxo_parser_parse_string(parser, ODL_DEFAULTS, amxd_dm_get_root(data_model));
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
 * @brief Starts the application.
 *
 * @param sig_name The signal name.
 * @param data The data associated with the signal.
 * @param priv Private data.
 */
void _app_start(UNUSED const char* const sig_name,
                UNUSED const amxc_var_t* const data,
                UNUSED void* const priv) {
    SAH_TRACEZ_NOTICE(ME, "app-start");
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
