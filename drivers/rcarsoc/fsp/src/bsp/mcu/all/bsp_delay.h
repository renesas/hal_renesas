/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef BSP_DELAY_H
#define BSP_DELAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Unit of the delay passed to R_BSP_SoftwareDelay(). The value is the number of units per second. */
typedef enum e_bsp_delay_units
{
    BSP_DELAY_UNITS_SECONDS      = 1U,
    BSP_DELAY_UNITS_MILLISECONDS = 1000U,
    BSP_DELAY_UNITS_MICROSECONDS = 1000000U,
} bsp_delay_units_t;

/*******************************************************************************************************************//**
 * Busy-wait for at least the requested time, using the free-running count of the Arm generic timer.
 * It does not depend on any operating system service and can be called from any context.
 *
 * @param[in]  delay  Number of units to wait.
 * @param[in]  units  Unit of the delay.
 **********************************************************************************************************************/
void R_BSP_SoftwareDelay(uint32_t delay, bsp_delay_units_t units);

#ifdef __cplusplus
}
#endif

#endif                                 /* BSP_DELAY_H */
