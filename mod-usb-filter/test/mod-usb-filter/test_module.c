#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

// #include <amxc/amxc.h>
// #include <amxc/amxc_macros.h>
// #include <amxp/amxp.h>

// #include <amxd/amxd_dm.h>
// #include <amxd/amxd_object.h>
// #include <amxd/amxd_transaction.h>
#include <amxut/amxut_bus.h>
#include <amxo/amxo.h>
#include <amxm/amxm.h>

#include "test_module.h"
#include "mod_usb_filter.h"

int test_setup(void** state) {
    amxut_bus_setup(state);

    assert_int_equal(filter_main(AMXO_START, amxut_bus_dm(), amxut_bus_parser()), 0);

    amxut_bus_handle_events();

    return 0;
}

int test_teardown(void** state) {
    assert_int_equal(filter_main(AMXO_STOP, amxut_bus_dm(), amxut_bus_parser()), 0);

    amxut_bus_teardown(state);

    return 0;
}