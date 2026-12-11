/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef RP_RLIN3_LIN_H
#define RP_RLIN3_LIN_H

#include "r_rlin3_lin.h"

/* Enabled only for the FSP LIN translation unit by its source compile definition. */
#if defined(RP_RLIN3_LIN_FSP_WAIT_OVERRIDE)
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

/* FSP LIN register waits return FSP_ERR_TIMEOUT when hardware does not respond. */
#define RP_RLIN3_LIN_REGISTER_TIMEOUT_US (1000U)

#undef FSP_HARDWARE_REGISTER_WAIT
#define FSP_HARDWARE_REGISTER_WAIT(reg, required_value)                              \
    do                                                                              \
    {                                                                               \
        if (!WAIT_FOR((reg) == (required_value), RP_RLIN3_LIN_REGISTER_TIMEOUT_US,     \
                      k_busy_wait(1U)))                                             \
        {                                                                           \
            return FSP_ERR_TIMEOUT;                                                 \
        }                                                                           \
    } while (0)
#endif

FSP_HEADER

/** Per-instance state for a header-only transfer. Initialize to zero. */
typedef struct st_rp_rlin3_lin_header_state
{
    bool    active;
    uint8_t lcuc;
    uint8_t ldfc;
    uint8_t lie;
    uint8_t irqs_to_restore;  /**< Sources masked by cleanup, retained across retries. */
} rp_rlin3_lin_header_state_t;

/* Caller serializes these functions with all channel APIs and interrupts.
 * While active, intercept channel interrupts BEFORE the FSP ISR: the FSP ISR
 * sets RTS in separate mode. Finish on HTRC, error, software timeout or stop.
 * Finish does not invoke callbacks. Publish completion only after it succeeds.
 */
fsp_err_t RP_RLIN3_LIN_StartFrameWrite(lin_ctrl_t * p_api_ctrl,
                                     rp_rlin3_lin_header_state_t * p_state, uint8_t id);
fsp_err_t RP_RLIN3_LIN_StartFrameFinish(lin_ctrl_t * p_api_ctrl,
                                      rp_rlin3_lin_header_state_t * p_state);

/* Caller serializes access and keeps the channel clock enabled. */
fsp_err_t RP_RLIN3_LIN_SetMode(lin_ctrl_t * p_api_ctrl, uint8_t lcuc);

/* Unmask a LIN interrupt without changing its INTC2 PE binding. */
void RP_RLIN3_LIN_IrqUnmask(IRQn_Type vector);

FSP_FOOTER
#endif /* RP_RLIN3_LIN_H */
