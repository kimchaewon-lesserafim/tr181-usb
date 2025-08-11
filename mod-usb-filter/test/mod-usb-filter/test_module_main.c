#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include "test_module.h"

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_set_hex_value),
        cmocka_unit_test(test_create_usb_device_interface),
        cmocka_unit_test(test_valid_hex_value),
        cmocka_unit_test(test_add_allowed_device),
        cmocka_unit_test(test_change_allowed_device),
        cmocka_unit_test(test_remove_allowed_device),
        cmocka_unit_test(test_add_device),
        cmocka_unit_test(test_change_intf),
    };
    return cmocka_run_group_tests(tests, test_setup, test_teardown);
}
