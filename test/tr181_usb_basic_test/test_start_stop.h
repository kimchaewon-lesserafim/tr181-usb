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

#ifndef __TEST_START_STOP_H__
#define __TEST_START_STOP_H__

int test_setup(void** state);
int test_teardown(void** state);

void test_can_start_plugin(void** state);
void test_can_stop_plugin(void** state);

#endif // __TEST_START_STOP_H__
