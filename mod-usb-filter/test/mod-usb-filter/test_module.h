#ifndef __TEST_MODULE_H__
#define __TEST_MODULE_H__

#ifdef __cplusplus
extern "C"
{
#endif

int test_setup(void** state);
int test_teardown(void** state);

void test_set_hex_value(void** state);
void test_create_usb_device_interface(void** state);
void test_valid_hex_value(void** state);
void test_add_allowed_device(void** state);
void test_change_allowed_device(void** state);
void test_remove_allowed_device(void** state);
void test_add_device(void** state);
void test_change_intf(void** state);

#ifdef __cplusplus
}
#endif

#endif // __TEST_MODULE_H__
