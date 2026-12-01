/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef R_TAUD_CFG_H_
#define R_TAUD_CFG_H_

/* Disabled by default to reduce code size. */
#ifndef TAUD_CFG_PARAM_CHECKING_ENABLE
 #define TAUD_CFG_PARAM_CHECKING_ENABLE   (0)
#endif

#define TAUD_CFG_CLOCK                 (75000000U)
#define TAUD_CFG_MULTI_SLAVE_ENABLE    (1)
#endif                                 /* R_TAUD_CFG_H_ */
