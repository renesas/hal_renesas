/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <zephyr/spinlock.h>
#include <zephyr/sys/util.h>

#include "rp_bsp_ecm.h"

#define RP_BSP_ECM_SOURCES_PER_REG 32U

/* ECMKCPROT protects the registers of all error sources and is shared by all cores */
static struct k_spinlock ecm_lock;

fsp_err_t RP_BSP_EcmErrorStatusClear(ecm_error_source_t source)
{
	uint32_t reg = (uint32_t)source / RP_BSP_ECM_SOURCES_PER_REG;
	uint32_t bit = (uint32_t)source % RP_BSP_ECM_SOURCES_PER_REG;
	k_spinlock_key_t key;

	if (reg >= ARRAY_SIZE(R_ECM0->ECMESSTC)) {
		return FSP_ERR_INVALID_ARGUMENT;
	}

	key = k_spin_lock(&ecm_lock);

	R_ECM0->ECMKCPROT = BSP_PRV_KEYCODE_ENABLE;
	R_ECM0->ECMESSTC[reg].ECMESSTC = 1UL << bit;
	R_ECM0->ECMKCPROT = BSP_PRV_KEYCODE_DISABLE;

	/* Dummy read and sync */
	BSP_INT_IOREG_DUMMY_READ_SYNCP(R_ECM0->ECMKCPROT);

	k_spin_unlock(&ecm_lock, key);

	return FSP_SUCCESS;
}
