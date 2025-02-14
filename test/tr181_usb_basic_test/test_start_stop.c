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

#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_transaction.h>
#include <amxo/amxo.h>
#include <amxm/amxm.h>

#include "usb-dm.h"
#include "usb.h"
#include "test_start_stop.h"
#include "mock.h"

static amxd_dm_t* dm = NULL;
static amxo_parser_t* parser = NULL;

int test_setup(UNUSED void** state) {
    amxd_object_t* root = NULL;
    int retval = 0;
    const char* odl =
        "%config {"
        "    include-dirs = ["
        "        \"../../odl/\""
        "    ];"
        "    modules = {"
        "        usb-directory = \"" MOD_DIR "\""
        "    };"
        "}"
        "include \"tr181-usb_definition.odl\";"
        "%define {"
        "}";

    assert_int_equal(amxd_dm_new(&dm), amxd_status_ok);
    assert_int_equal(amxo_parser_new(&parser), 0);

    root = amxd_dm_get_root(dm);
    assert_non_null(root);

    //events
    amxo_resolver_ftab_add(parser, "app_start", AMXO_FUNC(_app_start));

    test_init_dummy_dm(dm, parser);

    retval = amxo_parser_parse_string(parser, odl, root);
    printf("PARSER MESSAGE = %s\n", amxc_string_get(&parser->msg, 0));
    assert_int_equal(retval, 0);

    handle_events();

    return 0;
}

int test_teardown(UNUSED void** state) {
    amxp_sigmngr_emit_signal(&dm->sigmngr, "app:stop", NULL);
    handle_events();

    test_clean_dummy_dm(dm, parser);

    amxo_parser_delete(&parser);
    amxd_dm_delete(&dm);

    return 0;
}

void test_can_start_plugin(UNUSED void** state) {
    assert_int_equal(_main(0, dm, parser), 0);

    amxp_sigmngr_emit_signal(&dm->sigmngr, "app:start", NULL);
    handle_events();
}

void test_can_stop_plugin(UNUSED void** state) {
    assert_int_equal(_main(1, dm, parser), 0);
}
