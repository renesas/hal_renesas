/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "rp_rlin3_lin.h"
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#define RP_RLIN3_LIN_OPEN            (0x524C494EU)
#define RP_RLIN3_LIN_MODE_TIMEOUT_US (1000U)

typedef enum
{
    RP_RLIN3_IRQ_MASK,
    RP_RLIN3_IRQ_CLEAR,
    RP_RLIN3_IRQ_UNMASK
} rp_rlin3_irq_action_t;

enum
{
    RP_RLIN3_IRQ_COMMON = 1U << 0,
    RP_RLIN3_IRQ_TXI    = 1U << 1,
    RP_RLIN3_IRQ_RXI    = 1U << 2,
    RP_RLIN3_IRQ_ERI    = 1U << 3
};

void RP_RLIN3_LIN_IrqUnmask(IRQn_Type vector)
{
    if (((uint32_t) vector >= BSP_INTC1_VECTOR_MAX_ENTRIES) &&
        ((uint32_t) vector < BSP_INTC_VECTOR_MAX_ENTRIES))
    {
        R_INTC2->EEIC_b[vector].EIMK &= BSP_ENABLE_EIIC;
        BSP_INT_IOREG_DUMMY_READ_SYNCP(R_INTC2->EEIC[vector]);
    }
    else
    {
        R_BSP_IrqEnable(vector);
    }
}

static void rp_rlin3_lin_update_irq(IRQn_Type vector, uint8_t priority,
                                    uint8_t source, rp_rlin3_lin_header_state_t * p_state,
                                    rp_rlin3_irq_action_t action)
{
    if ((BSP_IRQ_DISABLED == priority) || (FSP_INVALID_VECTOR == vector))
    {
        return;
    }

    if (RP_RLIN3_IRQ_CLEAR == action)
    {
        R_BSP_IrqStatusClear(vector);
    }
    else if (RP_RLIN3_IRQ_MASK == action)
    {
        if (irq_is_enabled(vector))
        {
            p_state->irqs_to_restore |= source;
            R_BSP_IrqDisable(vector);
        }
    }
    else if ((p_state->irqs_to_restore & source) != 0U)
    {
        RP_RLIN3_LIN_IrqUnmask(vector);
    }
}

static void rp_rlin3_lin_apply_irq_action(rlin3_lin_extended_cfg_t const * p_extend,
                                          rp_rlin3_lin_header_state_t * p_state,
                                          rp_rlin3_irq_action_t action)
{
    if (0U == p_extend->lin_setting_u.lin_setting_b.interrupt_output)
    {
        rp_rlin3_lin_update_irq(p_extend->lin_irq, p_extend->lin_ipl,
                                RP_RLIN3_IRQ_COMMON, p_state, action);
        return;
    }

    rp_rlin3_lin_update_irq(p_extend->txi_irq, p_extend->txi_ipl,
                            RP_RLIN3_IRQ_TXI, p_state, action);
    rp_rlin3_lin_update_irq(p_extend->rxi_irq, p_extend->rxi_ipl,
                            RP_RLIN3_IRQ_RXI, p_state, action);
    rp_rlin3_lin_update_irq(p_extend->eri_irq, p_extend->eri_ipl,
                            RP_RLIN3_IRQ_ERI, p_state, action);
}

fsp_err_t RP_RLIN3_LIN_SetMode(lin_ctrl_t * p_api_ctrl, uint8_t lcuc)
{
    rlin3_lin_instance_ctrl_t * p_ctrl = (rlin3_lin_instance_ctrl_t *) p_api_ctrl;
    R_RLN30_Type * p_reg = p_ctrl->p_reg;
    uint8_t mask = R_RLN30_LMST_OMM0_Msk;

    if (lcuc & R_RLN30_LCUC_OM0_Msk)
    {
        mask |= R_RLN30_LMST_OMM1_Msk;
    }

    p_reg->LCUC = lcuc;
    return WAIT_FOR((p_reg->LMST & mask) == (lcuc & mask),
                    RP_RLIN3_LIN_MODE_TIMEOUT_US, k_busy_wait(1U)) ? FSP_SUCCESS : FSP_ERR_TIMEOUT;
}

/*******************************************************************************************************************//**
 * Starts asynchronous master header transmission without response data or checksum.
 * FSM separates header and response start requests.
 * This function sets FTS only. The caller must bypass the FSP ISR until Finish.
 *
 * @retval FSP_SUCCESS              Header transmission started.
 * @retval FSP_ERR_ASSERTION        A required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN         HAL has not opened the channel.
 * @retval FSP_ERR_INVALID_MODE     Master operation mode with header interrupts enabled is required.
 * @retval FSP_ERR_INVALID_ARGUMENT ID exceeds 6 bits.
 * @retval FSP_ERR_IN_USE           A transfer or header cleanup is pending.
 **********************************************************************************************************************/
fsp_err_t RP_RLIN3_LIN_StartFrameWrite(lin_ctrl_t * p_api_ctrl,
                                     rp_rlin3_lin_header_state_t * p_state, uint8_t id)
{
    rlin3_lin_instance_ctrl_t * p_ctrl = (rlin3_lin_instance_ctrl_t *) p_api_ctrl;

    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_state);
    FSP_ERROR_RETURN(RP_RLIN3_LIN_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(p_ctrl->p_cfg);
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);
    FSP_ASSERT(p_ctrl->p_reg);
    FSP_ERROR_RETURN(LIN_MODE_MASTER == p_ctrl->p_cfg->mode, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(RLIN3_LIN_MODE_OPERATION == p_ctrl->status, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(id <= 0x3FU, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(!p_state->active && (NULL == p_ctrl->p_data), FSP_ERR_IN_USE);

    R_RLN30_Type * p_reg = p_ctrl->p_reg;
    uint8_t mode_mask = R_RLN30_LMST_OMM0_Msk | R_RLN30_LMST_OMM1_Msk;

    FSP_ERROR_RETURN((p_reg->LMST & mode_mask) == mode_mask, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN((p_reg->LTRC & (R_RLN30_LTRC_FTS_Msk | R_RLN30_LTRC_RTS_Msk)) == 0U,
                     FSP_ERR_IN_USE);

    /* FSP Open enables SHIE in LIN reset mode. Only write LIE in reset mode. */
    FSP_ERROR_RETURN((p_reg->LIE & R_RLN30_LIE_SHIE_Msk) != 0U, FSP_ERR_INVALID_MODE);

    rlin3_lin_extended_cfg_t const * p_extend = p_ctrl->p_cfg->p_extend;
    bool common_irq = p_extend->lin_setting_u.lin_setting_b.interrupt_output == 0U;
    IRQn_Type header_irq = common_irq ? p_extend->lin_irq : p_extend->txi_irq;
    uint8_t header_ipl = common_irq ? p_extend->lin_ipl : p_extend->txi_ipl;

    /* A master header completion uses the common output or the TX output. */
    FSP_ERROR_RETURN((header_irq != FSP_INVALID_VECTOR) &&
                     (header_ipl != BSP_IRQ_DISABLED), FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(irq_is_enabled(header_irq), FSP_ERR_INVALID_MODE);

    p_state->irqs_to_restore = 0U;
    p_state->lcuc = p_reg->LCUC;
    p_state->ldfc = p_reg->LDFC_LIN;
    p_state->lie  = p_reg->LIE;

    uint8_t p0 = (id ^ (id >> 1U) ^ (id >> 2U) ^ (id >> 4U)) & 1U;
    uint8_t p1 = (~((id >> 1U) ^ (id >> 3U) ^ (id >> 4U) ^ (id >> 5U))) & 1U;

    p_ctrl->last_pid = id | (p0 << 6U) | (p1 << 7U);
    p_ctrl->tx_src_bytes = 0U;
    p_ctrl->rx_src_bytes = 0U;
    p_ctrl->rx_bytes_received = 0U;
    p_ctrl->rx_checksum = 0U;

    p_reg->LST = 0U;
    p_reg->LEST_LIN = 0U;
    rp_rlin3_lin_apply_irq_action(p_ctrl->p_cfg->p_extend, p_state, RP_RLIN3_IRQ_CLEAR);
    /* Classic, zero data; response never starts because RTS is never set. */
    p_reg->LDFC_LIN = R_RLN30_LDFC_LIN_FSM_Msk | R_RLN30_LDFC_LIN_RFT_Msk;
    p_reg->LIDB_LIN = p_ctrl->last_pid;
    p_state->active = true;
    p_reg->LTRC = R_RLN30_LTRC_FTS_Msk;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Ends or aborts a header-only transfer and restores the previous configuration.
 * FTS/RTS cannot be cleared by software. Enter LIN reset to clear them, then
 * restore operation mode.
 * On failure interrupts remain masked and active remains true. The caller must
 * retain transfer/PM ownership until a successful retry, e.g. via lin_stop().
 *
 * @retval FSP_SUCCESS       Channel restored, or no header transfer was active.
 * @retval FSP_ERR_ASSERTION A required pointer was NULL.
 * @retval FSP_ERR_TIMEOUT   A bounded mode transition did not complete.
 **********************************************************************************************************************/
fsp_err_t RP_RLIN3_LIN_StartFrameFinish(lin_ctrl_t * p_api_ctrl,
                                      rp_rlin3_lin_header_state_t * p_state)
{
    rlin3_lin_instance_ctrl_t * p_ctrl = (rlin3_lin_instance_ctrl_t *) p_api_ctrl;

    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_state);
    if (!p_state->active)
    {
        return FSP_SUCCESS;
    }

    R_RLN30_Type * p_reg = p_ctrl->p_reg;
    rlin3_lin_extended_cfg_t const * p_extend = p_ctrl->p_cfg->p_extend;

    /* Keep the selected sources masked until the channel and its status are restored. */
    rp_rlin3_lin_apply_irq_action(p_extend, p_state, RP_RLIN3_IRQ_MASK);
    fsp_err_t err = RP_RLIN3_LIN_SetMode(p_api_ctrl, p_state->lcuc & ~R_RLN30_LCUC_OM0_Msk);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_reg->LIE = p_state->lie;
    p_reg->LDFC_LIN = p_state->ldfc;
    err = RP_RLIN3_LIN_SetMode(p_api_ctrl, p_state->lcuc);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_reg->LST = 0U;
    p_reg->LEST_LIN = 0U;
    rp_rlin3_lin_apply_irq_action(p_extend, p_state, RP_RLIN3_IRQ_CLEAR);
    p_ctrl->p_data = NULL;
    p_ctrl->tx_src_bytes = 0U;
    p_ctrl->rx_src_bytes = 0U;
    p_ctrl->rx_bytes_received = 0U;
    p_state->active = false;
    rp_rlin3_lin_apply_irq_action(p_extend, p_state, RP_RLIN3_IRQ_UNMASK);

    return FSP_SUCCESS;
}
