/*
* Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef BSP_IRQ_H
#define BSP_IRQ_H

#include "bsp_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************************************************************
 * Setting of GICC
 **********************************************************************************************************************/

void     R_BSP_GICC_SetMaskLevel(uint32_t mask_level);
uint32_t R_BSP_GICC_GetMaskLevel(void);

#ifdef __cplusplus
}
#endif

#endif                                 /* BSP_IRQ_H */
