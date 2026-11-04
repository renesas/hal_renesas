/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Clock configuration for R-Car SoC.
 */

#ifndef BSP_CLOCK_CFG_H
#define BSP_CLOCK_CFG_H

/*
 * Counter frequency of the Arm generic timer in Hz. R_BSP_SoftwareDelay() uses it when CNTFRQ has
 * not been programmed by the boot software.
 */
#ifndef BSP_CFG_CLOCK_GENERIC_TIMER_HZ
 #define BSP_CFG_CLOCK_GENERIC_TIMER_HZ    (1066666666U)
#endif

#endif                                 /* BSP_CLOCK_CFG_H */
