#ifndef __TEST_MODULE_H__
#define __TEST_MODULE_H__

#ifdef __cplusplus
extern "C"
{
#endif

int test_setup(void** state);
int test_teardown(void** state);

#ifdef __cplusplus
}
#endif

#endif // __TEST_MODULE_H__
