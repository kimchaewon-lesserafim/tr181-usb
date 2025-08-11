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
#include <amxut/amxut_bus.h>
#include <amxo/amxo.h>
#include <amxm/amxm.h>

#include "test_module.h"

#include "usb_device.h"
#include "mod_usb_filter.h"
#include "filter_dm.h"
#include "helpers.h"

int test_setup(void** state) {
    amxd_object_t* root = NULL;
    amxd_trans_t trans;

    amxut_bus_setup(state);

    amxd_trans_init(&trans);

    root = amxd_dm_get_root(amxut_bus_dm());
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_added", AMXO_FUNC(_usb_device_added)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_changed", AMXO_FUNC(_usb_device_changed)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_removed", AMXO_FUNC(_usb_device_removed)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_interface_added", AMXO_FUNC(_usb_device_interface_added)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_interface_changed", AMXO_FUNC(_usb_device_interface_changed)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_device_interface_removed", AMXO_FUNC(_usb_device_interface_removed)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_allowed_device_added", AMXO_FUNC(_usb_allowed_device_added)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_allowed_device_changed", AMXO_FUNC(_usb_allowed_device_changed)), 0);
    assert_int_equal(amxo_resolver_ftab_add(amxut_bus_parser(), "usb_allowed_device_removed", AMXO_FUNC(_usb_allowed_device_removed)), 0);

    assert_int_equal(amxo_parser_parse_file(amxut_bus_parser(), "../../../odl/tr181-usb_definition.odl", root), 0);
    assert_int_equal(amxo_parser_parse_file(amxut_bus_parser(), "../../odl/mod-usb-filter-definition.odl", root), 0); // TODO SMAES rename to filter_def ??
    assert_int_equal(amxo_parser_parse_file(amxut_bus_parser(), "../../../odl/defaults.d/00_tr181-usb_default.odl", root), 0);

    assert_int_equal(_filter_main(AMXO_START, amxut_bus_dm(), amxut_bus_parser()), 0);

    amxut_bus_handle_events();

    // Add first host
    amxd_trans_select_pathf(&trans, "USB.USBHosts.Host.");
    amxd_trans_add_inst(&trans, 0, "usb-Host-1");
    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();

    return 0;
}

int test_teardown(void** state) {
    assert_int_equal(_filter_main(AMXO_STOP, amxut_bus_dm(), amxut_bus_parser()), 0);

    amxut_bus_teardown(state);

    return 0;
}

void test_set_hex_value(UNUSED void** state) {
    char* result = NULL;

    result = set_hex_value("0xAB");
    assert_string_equal(result, "AB");
    free(result);
    result = set_hex_value("0XAB");
    assert_string_equal(result, "AB");
    free(result);
    result = set_hex_value("0xABCD");
    assert_string_equal(result, "ABCD");
    free(result);
    result = set_hex_value("0x1234");
    assert_string_equal(result, "1234");
    free(result);
    result = set_hex_value("0xFF:0x02:0x02,0x*E:0xFB:0x**");
    assert_string_equal(result, "FF:02:02,*E:FB:**");
    free(result);

    result = set_hex_value(NULL);
    assert_string_equal(result, "");
    free(result);

    result = set_hex_value("FF");
    assert_string_equal(result, "FF");
    free(result);

    result = set_hex_value("a");
    assert_string_equal(result, "a");
    free(result);

    result = set_hex_value("ABCDEFgh");
    assert_string_equal(result, "ABCDEFgh");
    free(result);

    result = set_hex_value("");
    assert_string_equal(result, "");
    free(result);
}

void test_create_usb_device_interface(UNUSED void** state) {
    usb_device_interface_t* intf = NULL;

    intf = create_usb_device_interface("FF:02:01");
    assert_string_equal(intf->interface_class, "FF");
    assert_string_equal(intf->interface_subclass, "02");
    assert_string_equal(intf->interface_protocol, "01");
    usb_device_interface_clean(intf);
    free(intf);

    intf = create_usb_device_interface("1*:*:A5");
    assert_string_equal(intf->interface_class, "1*");
    assert_string_equal(intf->interface_subclass, "*");
    assert_string_equal(intf->interface_protocol, "A5");
    usb_device_interface_clean(intf);
    free(intf);

    intf = create_usb_device_interface("*:");
    assert_string_equal(intf->interface_class, "*");
    assert_string_equal(intf->interface_subclass, "");
    assert_string_equal(intf->interface_protocol, "");
    usb_device_interface_clean(intf);
    free(intf);
}

void test_valid_hex_value(UNUSED void** state) {
    /* Exact matches */
    assert_true(is_valid_hex_number("54", "54"));
    assert_false(is_valid_hex_number("54", "53"));

    /* Wildcard last char */
    assert_true(is_valid_hex_number("5*", "54"));
    assert_true(is_valid_hex_number("5*", "5A"));
    assert_true(is_valid_hex_number("5*", "50"));
    assert_false(is_valid_hex_number("5*", "60"));

    /* Wildcard first char */
    assert_true(is_valid_hex_number("*4", "54"));
    assert_true(is_valid_hex_number("*4", "A4"));
    assert_false(is_valid_hex_number("*4", "AB"));

    /* All wildcards */
    assert_true(is_valid_hex_number("**", "54"));
    assert_true(is_valid_hex_number("**", "FF"));

    /* 3-character tests */
    assert_true(is_valid_hex_number("ABC", "ABC"));
    assert_true(is_valid_hex_number("AB*", "ABE"));
    assert_true(is_valid_hex_number("A*F", "ACF"));
    assert_false(is_valid_hex_number("A*F", "AB0"));
    assert_true(is_valid_hex_number("*B*", "1B2"));
    assert_true(is_valid_hex_number("*B*", "ABF"));
    assert_false(is_valid_hex_number("*B*", "AXY"));
    assert_true(is_valid_hex_number("***", "1A2"));   /* All wildcard */
    assert_true(is_valid_hex_number("***", "FFF"));
    assert_true(is_valid_hex_number("*A*", "BA9"));   /* Middle fixed */
    assert_false(is_valid_hex_number("*A*", "B0C"));  /* Middle mismatch */
    assert_true(is_valid_hex_number("**C", "99C"));   /* Last fixed */
    assert_false(is_valid_hex_number("**C", "99D"));  /* Last mismatch */
    assert_true(is_valid_hex_number("A**", "A1B"));   /* First fixed */
    assert_false(is_valid_hex_number("A**", "B1B"));  /* First mismatch */

    /* 4-character tests */
    assert_true(is_valid_hex_number("1234", "1234"));
    assert_true(is_valid_hex_number("12*4", "12A4"));
    assert_true(is_valid_hex_number("1**4", "1FF4"));
    assert_true(is_valid_hex_number("****", "9ABC"));
    assert_true(is_valid_hex_number("*2*4", "A2B4"));  /* Wildcards at edges */
    assert_false(is_valid_hex_number("*2*4", "A3B4")); /* Middle mismatch */
    assert_true(is_valid_hex_number("**3*", "AB3F"));  /* Two wildcards start */
    assert_false(is_valid_hex_number("**3*", "AB4F")); /* Fixed char mismatch */
    assert_true(is_valid_hex_number("*B**", "1B34"));  /* Second char fixed */
    assert_false(is_valid_hex_number("*B**", "1C34")); /* Second char mismatch */

    /* Length mismatches */
    assert_false(is_valid_hex_number("12*4", "12"));
    assert_false(is_valid_hex_number("AB", "ABC"));

    /* Case-insensitivity */
    assert_true(is_valid_hex_number("A*", "aF"));
    assert_true(is_valid_hex_number("AB", "ab"));
}

void test_add_allowed_device(UNUSED void** state) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.AllowedDevice.");
    amxd_trans_add_inst(&trans, 0, "test1");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans, "DeviceClass", "0xFF");
    amxd_trans_set_value(cstring_t, &trans, "DeviceProtocol", "0xF*");
    amxd_trans_set_value(cstring_t, &trans, "DeviceSubClass", "");
    amxd_trans_set_value(cstring_t, &trans, "ProductID", "0x55");
    amxd_trans_set_value(cstring_t, &trans, "VendorID", "0x*");

    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();

    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.AllowedDevice.");
    amxd_trans_add_inst(&trans, 0, "test2");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans, "DeviceClass", "");
    amxd_trans_set_value(cstring_t, &trans, "DeviceProtocol", "0x12");
    amxd_trans_set_value(cstring_t, &trans, "DeviceSubClass", "");
    amxd_trans_set_value(cstring_t, &trans, "ProductID", "0x55");
    amxd_trans_set_value(cstring_t, &trans, "VendorID", "0x*");

    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();
}

void test_change_allowed_device(UNUSED void** state) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.AllowedDevice.2");
    amxd_trans_set_value(bool, &trans, "Enable", true);
    amxd_trans_set_value(cstring_t, &trans, "DeviceClass", "0x*F");
    amxd_trans_set_value(cstring_t, &trans, "DeviceProtocol", "0x**");
    amxd_trans_set_value(cstring_t, &trans, "DeviceSubClass", "0X23");
    amxd_trans_set_value(cstring_t, &trans, "ProductID", "0x5*");
    amxd_trans_set_value(cstring_t, &trans, "VendorID", "0x**");
    amxd_trans_set_value(cstring_t, &trans, "Interfaces", "0x**:0x23:0xAB,0x44:0xCD:0xBD");

    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();

}

void test_remove_allowed_device(UNUSED void** state) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.AllowedDevice.");
    amxd_trans_del_inst(&trans, 0, "test1");
    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();
}

void test_add_device(UNUSED void** state) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.Host.1.Device.");
    amxd_trans_add_inst(&trans, 0, NULL);
    amxd_trans_set_value(cstring_t, &trans, "DeviceClass", "00");
    amxd_trans_set_value(cstring_t, &trans, "DeviceProtocol", "00");
    amxd_trans_set_value(cstring_t, &trans, "DeviceSubClass", "00");
    amxd_trans_set_value(cstring_t, &trans, "ProductID", "2049");
    amxd_trans_set_value(cstring_t, &trans, "VendorID", "11388");
    amxd_trans_select_pathf(&trans, ".Configuration.");
    amxd_trans_add_inst(&trans, 0, NULL);
    amxd_trans_select_pathf(&trans, ".Interface.");
    amxd_trans_add_inst(&trans, 0, NULL);
    amxd_trans_set_value(cstring_t, &trans, "InterfaceClass", "ff");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceNumber", "0");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceProtocol", "30");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceSubClass", "ff");
    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();
}

void test_change_intf(UNUSED void** state) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "USB.USBHosts.Host.1.Device.1.Configuration.1.Interface.1.");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceClass", "aa");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceNumber", "5");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceProtocol", "03");
    amxd_trans_set_value(cstring_t, &trans, "InterfaceSubClass", "00");
    assert_int_equal(amxd_trans_apply(&trans, amxut_bus_dm()), 0);
    amxd_trans_clean(&trans);
    amxut_bus_handle_events();
}
