/*
* Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "bsp_api.h"
#include "bsp_irq.h"

#include <zephyr/arch/cpu.h>
#include <zephyr/sys/barrier.h>

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Set interrupt mask level to Interrupt Priority Mask Register.
 *
 * @param[in]    mask_level  Mask level.
 **********************************************************************************************************************/
void R_BSP_GICC_SetMaskLevel(uint32_t mask_level)
{
    write_sysreg(mask_level & 0xFFU, ICC_PMR_EL1);
    barrier_isync_fence_full();
}

/*******************************************************************************************************************//**
 * Get interrupt mask level information from Interrupt Priority Mask Register.
 *
 * @retval   value   Information of mask level.
 **********************************************************************************************************************/
uint32_t R_BSP_GICC_GetMaskLevel(void)
{
    uint32_t mask_level = read_sysreg(ICC_PMR_EL1);

    barrier_isync_fence_full();

    return mask_level & 0xFFU;
}
