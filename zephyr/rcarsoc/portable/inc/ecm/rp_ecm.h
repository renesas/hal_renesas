/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef RP_ECM_H
#define RP_ECM_H

#include "r_ecm.h"

FSP_HEADER

/* No pending ECM error source */
#define ECM_ERROR_SOURCE_NONE    (0xFFFFFFFFU)

fsp_err_t RP_ECM_ErrorDetectionConfigure(ecm_ctrl_t const * p_api_ctrl,
                                         ecm_error_source_t err_source,
                                         uint8_t            detection_enable);

fsp_err_t RP_ECM_ErrorReactionConfigure(ecm_ctrl_t const * p_api_ctrl,
                                        ecm_error_source_t err_source,
                                        ecm_err_action_t   err_action);

fsp_err_t RP_ECM_PendingSourceGet(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t * p_err_source);

FSP_FOOTER

#endif /* RP_ECM_H */
