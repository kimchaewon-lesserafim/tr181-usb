#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include "test_module.h"

int main(void) {
    const struct CMUnitTest tests[] = {
    };
    return cmocka_run_group_tests(tests, test_setup, test_teardown);
}
