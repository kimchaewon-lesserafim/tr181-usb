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

#ifndef __COMMON_MOCK_H__
#define __COMMON_MOCK_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxo/amxo.h>
#include <amxb/amxb_register.h>
#include <amxb/amxb_be.h>
#include <amxb/amxb_connect.h>

// dummy backend functions
int test_register_dummy_be(void);
int test_unregister_dummy_be(void);
void connection_read(UNUSED int fd, UNUSED void* priv);

void test_init_dummy_dm(amxd_dm_t* dm, amxo_parser_t* parser);
void test_clean_dummy_dm(amxd_dm_t* dm, amxo_parser_t* parser);

void handle_events(void);

#endif // __COMMON_MOCK_H__
