/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "rp_ecm.h"

/* "ECM" in ASCII, used to determine if the module is open */
#define ECM_OPEN    (0x0045434DU)

static void rp_ecm_prv_source_bit_write(volatile uint32_t * p_reg, uint32_t source_mask, uint8_t enable);

/* Enable or disable error detection (ECMERRCTLR) of one error source */
fsp_err_t RP_ECM_ErrorDetectionConfigure (ecm_ctrl_t const * p_api_ctrl,
                                          ecm_error_source_t err_source,
                                          uint8_t            detection_enable)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(err_source < ECM_ERROR_SOURCE_MAX, FSP_ERR_ASSERTION);

    uint32_t const ecm_instance = err_source / R_ECM0_ERROR_SOURCE_BITS_PER_REGISTER;
    uint32_t const source_mask  = R_ECM0_ERROR_SOURCE_BIT_MASK(err_source % R_ECM0_ERROR_SOURCE_BITS_PER_REGISTER);

    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;
    rp_ecm_prv_source_bit_write(&p_ctrl->p_reg_ecm0->ECMERRCTLR[ecm_instance], source_mask, detection_enable);
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;

    return FSP_SUCCESS;
}

/* Configure interrupt notification (ECMERRINCR) and internal reset (ECMERRRSTR) of one error source */
fsp_err_t RP_ECM_ErrorReactionConfigure (ecm_ctrl_t const * p_api_ctrl,
                                         ecm_error_source_t err_source,
                                         ecm_err_action_t   err_action)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    uint32_t const        action = (uint32_t) err_action;

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(err_source < ECM_ERROR_SOURCE_MAX, FSP_ERR_ASSERTION);
    FSP_ERROR_RETURN(0U == (action & ~((uint32_t) ECM_ERR_ACTION_INTERRUPT | (uint32_t) ECM_ERR_ACTION_RESET)),
                     FSP_ERR_ASSERTION);

    uint32_t const ecm_instance     = err_source / R_ECM0_ERROR_SOURCE_BITS_PER_REGISTER;
    uint32_t const source_mask      = R_ECM0_ERROR_SOURCE_BIT_MASK(err_source % R_ECM0_ERROR_SOURCE_BITS_PER_REGISTER);
    uint8_t const  interrupt_enable = (0U != (action & (uint32_t) ECM_ERR_ACTION_INTERRUPT)) ? 1U : 0U;
    uint8_t const  reset_enable     = (0U != (action & (uint32_t) ECM_ERR_ACTION_RESET)) ? 1U : 0U;

    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;
    rp_ecm_prv_source_bit_write(&p_ctrl->p_reg_ecm0->ECMERRINCR[ecm_instance], source_mask, interrupt_enable);
    rp_ecm_prv_source_bit_write(&p_ctrl->p_reg_ecm0->ECMERRRSTR[ecm_instance], source_mask, reset_enable);
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;

    return FSP_SUCCESS;
}

/*
 * Get the first error source pending on the ECM interrupt (ECMERRSTSR & ECMERRINCR).
 * The status is not cleared here, the caller clears it with R_ECM_ErrorOutClear().
 */
fsp_err_t RP_ECM_PendingSourceGet (ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t * p_err_source)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_err_source);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    *p_err_source = ECM_ERROR_SOURCE_NONE;

    /* ECMERRINTSTSR0/1 have one bit per pending bank */
    for (uint32_t interrupt_status_index = 0U; interrupt_status_index < 2U; interrupt_status_index++)
    {
        uint32_t bank_pending = (0U == interrupt_status_index) ? p_ctrl->p_reg_ecm0->ECMERRINTSTSR0 :
                                                              p_ctrl->p_reg_ecm0->ECMERRINTSTSR1;

        for (uint32_t bank_bit = 0U; bank_bit < 32U; bank_bit++)
        {
            if (0U == (bank_pending & R_ECM0_ERROR_SOURCE_BIT_MASK(bank_bit)))
            {
                continue;
            }

            uint32_t const bank           = (interrupt_status_index * 32U) + bank_bit;
            uint32_t const source_pending = p_ctrl->p_reg_ecm0->ECMERRSTSR[bank] &
                                            p_ctrl->p_reg_ecm0->ECMERRINCR[bank];

            for (uint32_t source_bit = 0U; source_bit < 32U; source_bit++)
            {
                if (0U != (source_pending & R_ECM0_ERROR_SOURCE_BIT_MASK(source_bit)))
                {
                    *p_err_source = (bank * 32U) + source_bit;
                    return FSP_SUCCESS;
                }
            }

            /* Source cleared between the two reads, keep scanning */
        }
    }

    return FSP_ERR_NOT_FOUND;
}

/* Set or clear one source bit in a per-source register, write protection must already be released */
static void rp_ecm_prv_source_bit_write (volatile uint32_t * p_reg, uint32_t source_mask, uint8_t enable)
{
    if (0U != enable)
    {
        *p_reg |= source_mask;
    }
    else
    {
        *p_reg &= ~source_mask;
    }
}
