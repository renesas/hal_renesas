/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/
#include "r_ecm.h"                     /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/

/** "ECM" in ASCII, used to determine if the module is open */
#define ECM_OPEN                                 (0x0045434DU)

#define ECM_PRV_DIV32(x)     ((x) >> 5U)  /* PRQA S 3472 # Advisory D-4.9 */
#define ECM_PRV_REMAIN(x)    ((x) & 0x1F) /* PRQA S 3472 # Advisory D-4.9 */

/* Register write values */
#define ECM_PRV_ECMERRCTLR_CLEAR         (0x00000000UL)
#define ECM_PRV_ECMERRINCR_CLEAR         (0x00000000UL)
#define ECM_PRV_ECMERRRSTR_CLEAR         (0x00000000UL)
#define ECM_PRV_ECMERROMKR_CLEAR         (0x00000000UL)
#define ECM_PRV_ECMERRSTSR_CLEAR         (0xFFFFFFFFUL)
#define ECM_PRV_SAFCLERRENR_CLEAR        (0xFFFFFFFFUL)
#define ECM_PRV_SAFCTLR_CLEAR            (0x00000000UL)
#define ECM_PRV_ECMERROUTCTLR_RELEASE    (0xACCE0001UL)

/**********************************************************************************************************************
 * Private function prototypes
 *********************************************************************************************************************/
static void r_ecm_config_error_source(ecm_instance_ctrl_t * p_ctrl);
static void r_ecm_prv_clear_error_out(ecm_instance_ctrl_t * p_ctrl, ecm_error_source_t err_source);
static void r_ecm_prv_release_error_out(ecm_instance_ctrl_t * p_ctrl);

#if ECM_CFG_PARAM_CHECKING_ENABLE
static fsp_err_t r_ecm_open_parameter_checking(ecm_instance_ctrl_t * p_ctrl, ecm_cfg_t const * const p_cfg);

#endif

/**********************************************************************************************************************
 * Global variables
 *********************************************************************************************************************/

/* Implementation for ECM API */
const ecm_api_t g_ecm_on_ecm =                        /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = R_ECM_Open,                /* PRQA S 3635 # Advisory R-17.12 */
    .close               = R_ECM_Close,               /* PRQA S 3635 # Advisory R-17.12 */
    .errorOutClear       = R_ECM_ErrorOutClear,       /* PRQA S 3635 # Advisory R-17.12 */
    .pseudoErrorGenerate = R_ECM_PseudoErrorGenerate, /* PRQA S 3635 # Advisory R-17.12 */
    .errorStatusRead     = R_ECM_ErrorStatusRead,     /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet         = R_ECM_CallbackSet,         /* PRQA S 3635 # Advisory R-17.12 */
    .loopbackExecute     = R_ECM_LoopbackExecute,     /* PRQA S 3635 # Advisory R-17.12 */
    .delayTimerStart     = R_ECM_DelayTimerStart,     /* PRQA S 3635 # Advisory R-17.12 */
    .delayTimerStop      = R_ECM_DelayTimerStop,      /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/******************************************************************************************************************//**
 * @addtogroup ECM
 * @{
 *********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Function
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * Configure ECM module and release the error output. Implements @ref ecm_api_t::open.
 *
 * Error detection is enabled for the sources set in int_notify, internal_reset or err_mask.  Detection of any other
 * source is left unchanged.
 *
 * On this ECM a set bit in err_mask enables the error output (ERROROUT#) of the source, as ECMERROMKR = 1 means not
 * masked.  The error output of the other sources is left unchanged.
 *
 * The ECM interrupt and its priority are handled by the caller.  The ecm_cfg_t fields without an equivalent in this
 * ECM are ignored: the interrupt and priority fields, int_type, enable_feint, clear_invalidation,
 * clear_invalidation_clk_cycles, err_trigger, error_trigger_sig, errorout_pin and p_extend.
 *
 * @retval FSP_SUCCESS                    Successful open.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 * @retval FSP_ERR_UNSUPPORTED            A callback, the dynamic error output or the delay timer is configured.
 *********************************************************************************************************************/
fsp_err_t R_ECM_Open (ecm_ctrl_t const * p_api_ctrl, ecm_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Load module control from application */
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    err = r_ecm_open_parameter_checking(p_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* The ECM interrupt is handled by the caller, so a callback would never be called (see R_ECM_CallbackSet). */
    FSP_ERROR_RETURN(NULL == p_cfg->p_callback, FSP_ERR_UNSUPPORTED);

    /* The dynamic error output (ECMDYNCTRLR) and the delay timer (ECMDTMCFGR, ECMDTMCMPR) are not supported. */
    FSP_ERROR_RETURN(ECM_PULSE_CONFIG_NON_DYNAMIC == p_cfg->dynamic_mode, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(0U == p_cfg->delay_timer_compare_value, FSP_ERR_UNSUPPORTED);

    for (uint32_t ecm_instance = 0U; ecm_instance < ECM_INSTANCE_MAX; ecm_instance++)
    {
        FSP_ERROR_RETURN(0U == p_cfg->delay_timer_cfg[ecm_instance], FSP_ERR_UNSUPPORTED);
    }

    /* One ECM register block with one merged interrupt output. */
    R_ECM0_Type * p_reg = (R_ECM0_Type *) R_ECM0;  /* PRQA S 0306 # Advisory R-11.4 */

    /* Load configuration from application */
    p_ctrl->p_cfg      = p_cfg;
    p_ctrl->p_reg_ecm0 = p_reg;

    /* No callback is dispatched by this driver. */
    p_ctrl->p_callback        = NULL;
    p_ctrl->p_context         = NULL;
    p_ctrl->p_callback_memory = NULL;

    /* Start to write configuration parameters to ECM register */
    r_ecm_config_error_source(p_ctrl);

    /* Release the error output only after the error output masks are configured */
    r_ecm_prv_release_error_out(p_ctrl);

    /* Mark driver as open by initializing "ECM" in its ASCII equivalent. */
    p_ctrl->open = ECM_OPEN;

    return err;
}

/******************************************************************************************************************//**
 * Clean up ECM state. Implements @ref ecm_api_t::close.
 *
 * Error detection is disabled for every source, including the sources enabled after reset.  Only the sources set in the
 * configuration are enabled again by R_ECM_Open.
 *
 * @retval FSP_SUCCESS           Successful close.
 * @retval FSP_ERR_ASSERTION     An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN      Handle is not initialized.  Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_Close (ecm_ctrl_t const * p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    uint8_t               ecm_instance;
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_ctrl->p_cfg);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* The interrupt is disconnected by the caller.  Reset only the ECM registers here. */
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;

    /* Stop every pseudo error, then disable pseudo error generation (SAFCTLR.DBGEN). */
    p_ctrl->p_reg_ecm0->SAFCLERRENR = ECM_PRV_SAFCLERRENR_CLEAR;
    p_ctrl->p_reg_ecm0->SAFCTLR     = ECM_PRV_SAFCTLR_CLEAR;

    for (ecm_instance = 0U; ecm_instance < ECM_INSTANCE_MAX; ecm_instance++)
    {
        p_ctrl->p_reg_ecm0->ECMERRCTLR[ecm_instance] = ECM_PRV_ECMERRCTLR_CLEAR;
        p_ctrl->p_reg_ecm0->ECMERRINCR[ecm_instance] = ECM_PRV_ECMERRINCR_CLEAR;
        p_ctrl->p_reg_ecm0->ECMERRSTSR[ecm_instance] = ECM_PRV_ECMERRSTSR_CLEAR;
        p_ctrl->p_reg_ecm0->ECMERRRSTR[ecm_instance] = ECM_PRV_ECMERRRSTR_CLEAR;
        p_ctrl->p_reg_ecm0->ECMERROMKR[ecm_instance] = ECM_PRV_ECMERROMKR_CLEAR;
    }
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;

    p_ctrl->open = 0U;
    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Clear the status of one error source. Implements @ref ecm_api_t::errorOutClear.
 *
 * A pseudo error generated on the source is stopped first.  ERROROUT# is released by hardware when no error that is
 * not masked (ECMERROMKR) remains.
 *
 * @retval FSP_SUCCESS              The error source status was cleared.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized.  Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_ErrorOutClear (ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source) /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(err_source < ECM_ERROR_SOURCE_MAX, FSP_ERR_ASSERTION);

    r_ecm_prv_clear_error_out(p_ctrl, err_source);

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Generate a pseudo error on one error source, handled as a real error. Implements
 * @ref ecm_api_t::pseudoErrorGenerate.
 *
 * The pseudo error bits are shared by all banks and applied to the bank selected by SAFCTLR.REGSEL, so pseudo errors
 * can be active in one bank only.  Clear the active pseudo errors with R_ECM_ErrorOutClear before generating one in
 * another bank.
 *
 * @retval FSP_SUCCESS              The pseudo error was generated.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized. Call R_ECM_Open to initialize the control block.
 * @retval FSP_ERR_IN_USE           A pseudo error is still active in another bank.
 *********************************************************************************************************************/
fsp_err_t R_ECM_PseudoErrorGenerate (ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source) /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Check the source before narrowing to uint8_t: a larger value would wrap to a valid bank. */
    FSP_ERROR_RETURN(err_source < ECM_ERROR_SOURCE_MAX, FSP_ERR_ASSERTION);

    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32((uint32_t) err_source);              /* PRQA S 3469 # Advisory D-4.9 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t ecm_source_idx = (uint8_t) ECM_PRV_REMAIN((uint32_t) err_source);           /* PRQA S 1841, 3469, 4542 # DP_MSR_R-10.4_UC1, Advisory D-4.9, DP_MSR_R-10.1_UC1 */

    /* Changing the bank would move the active pseudo errors to the sources of the new bank. */
    FSP_ERROR_RETURN((0U == p_ctrl->p_reg_ecm0->SAFSTSR) ||
                     ((uint32_t) ecm_instance == (p_ctrl->p_reg_ecm0->SAFCTLR & R_ECM0_SAFCTLR_REGSEL_Msk)),
                     FSP_ERR_IN_USE);

    /* Pseudo error generation selects a bank in SAFCTLR and a source bit in SAFSTERRENR. */
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;
    p_ctrl->p_reg_ecm0->SAFCTLR = R_ECM0_SAFCTLR_DBGEN_Msk | ecm_instance;
    p_ctrl->p_reg_ecm0->SAFSTERRENR = R_ECM0_ERROR_SOURCE_BIT_MASK(ecm_source_idx);
    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref ecm_api_t::callbackSet.
 *
 * Not supported: error notification is delivered by the caller's interrupt handler.
 *
 * @retval  FSP_ERR_UNSUPPORTED          This function is not supported.
 *********************************************************************************************************************/
fsp_err_t R_ECM_CallbackSet (ecm_ctrl_t const          * p_api_ctrl,                         /* PRQA S 1505 # Advisory R-8.7 */
    void (                    * p_callback)(ecm_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
    void const * const          p_context,
    ecm_callback_args_t * const p_callback_memory)
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_callback);
    FSP_PARAMETER_NOT_USED(p_context);
    FSP_PARAMETER_NOT_USED(p_callback_memory);

    /* Return the unsupported error. */
    FSP_RETURN(FSP_ERR_UNSUPPORTED);
}

/******************************************************************************************************************//**
 * Start the delay timer. Implements @ref ecm_api_t::delayTimerStart.
 *
 * Not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED      This function is not supported.
 *********************************************************************************************************************/
fsp_err_t R_ECM_DelayTimerStart (ecm_ctrl_t const * p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    /* Return the unsupported error. */
    FSP_RETURN(FSP_ERR_UNSUPPORTED);
}

/******************************************************************************************************************//**
 * Stop the delay timer. Implements @ref ecm_api_t::delayTimerStop.
 *
 * Not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED      This function is not supported.
 *********************************************************************************************************************/
fsp_err_t R_ECM_DelayTimerStop (ecm_ctrl_t const * p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    /* Return the unsupported error. */
    FSP_RETURN(FSP_ERR_UNSUPPORTED);
}

/******************************************************************************************************************//**
 * Check internal reset event
 *
 * Not supported: reset-cause decoding is not implemented.  *event is set to ECM_EVENT_NONE.
 *
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_UNSUPPORTED          This function is not supported.
 *********************************************************************************************************************/
fsp_err_t R_ECM_InternalResetCheck (ecm_event_t * event) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != event);
#endif

    *event = ECM_EVENT_NONE;
    return FSP_ERR_UNSUPPORTED;
}

/******************************************************************************************************************//**
 * ECM Loopback Test using PPR register. Implements @ref ecm_api_t::loopbackExecute.
 *
 * Not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED      This function is not supported.
 *********************************************************************************************************************/
fsp_err_t R_ECM_LoopbackExecute (ecm_ctrl_t const * p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    /* Return the unsupported error. */
    FSP_RETURN(FSP_ERR_UNSUPPORTED);
}

/******************************************************************************************************************//**
 * Read the status (ECMERRSTSR) of one error source. Implements @ref ecm_api_t::errorStatusRead.
 *
 * @retval FSP_SUCCESS              ECM read error source status successfully.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized. Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_ErrorStatusRead (ecm_ctrl_t const  * p_api_ctrl,       /* PRQA S 1505 # Advisory R-8.7 */
                                 ecm_error_source_t  err_source,
                                 ecm_error_state_t * p_err_state)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_err_state);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(err_source < ECM_ERROR_SOURCE_MAX, FSP_ERR_ASSERTION);

    /* Error not occurred */
    *p_err_state = ECM_ERROR_STATE_NOT_OCCURRED;

    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32((uint32_t) err_source);                            /* PRQA S 3469 # Advisory D-4.9 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t  ecm_source_idx = (uint8_t) ECM_PRV_REMAIN((uint32_t) err_source);                        /* PRQA S 1841, 3469, 4542 # DP_MSR_R-10.4_UC1, Advisory D-4.9, DP_MSR_R-10.1_UC1 */
    uint32_t idx_match      = ((uint32_t) 1U << ecm_source_idx);                                      /* PRQA S 4543 # DP_MSR_R-10.1_UC1 */

    if (idx_match == (p_ctrl->p_reg_ecm0->ECMERRSTSR[ecm_instance] & idx_match))
    {
        *p_err_state = ECM_ERROR_STATE_OCCURRED;
    }

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * @} (end addtogroup ECM)
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private Functions
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * @brief Private function to clear error output
 *
 * SAFCLERRENR only stops a pseudo error, so it is written only when pseudo error generation is enabled and
 * SAFCTLR.REGSEL selects the bank of the source.  Writing it for a real error would stop an unrelated pseudo error
 * on the same bit of the selected bank.
 *
 * @param[in] p_ctrl     Pointer to Control block structure
 * @param[in] err_source Error source to clear
 *
 *********************************************************************************************************************/
static void r_ecm_prv_clear_error_out (ecm_instance_ctrl_t * p_ctrl, ecm_error_source_t err_source) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32(err_source);                                     /* PRQA S 3469, 4393, 4523 # Advisory D-4.9, DP_MSR_R-10.8_UC1, DP_MSR_R-10.1_UC1 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t ecm_source_idx = (uint8_t) ECM_PRV_REMAIN(err_source);                                  /* PRQA S 3469, 4393, 4522, 4542 # Advisory D-4.9, DP_MSR_R-10.8_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    if (ecm_instance < ECM_INSTANCE_MAX)
    {
        uint32_t const safctlr = p_ctrl->p_reg_ecm0->SAFCTLR;

        p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;

        /* Stop a pseudo error on this source first, otherwise it sets the status again. */
        if ((0U != (safctlr & R_ECM0_SAFCTLR_DBGEN_Msk)) &&
            ((uint32_t) ecm_instance == (safctlr & R_ECM0_SAFCTLR_REGSEL_Msk)))
        {
            p_ctrl->p_reg_ecm0->SAFCLERRENR = R_ECM0_ERROR_SOURCE_BIT_MASK(ecm_source_idx);

            /* Disable pseudo error generation (SAFCTLR.DBGEN) once no pseudo error is left. */
            if (0U == p_ctrl->p_reg_ecm0->SAFSTSR)
            {
                p_ctrl->p_reg_ecm0->SAFCTLR = ECM_PRV_SAFCTLR_CLEAR;
            }
        }

        p_ctrl->p_reg_ecm0->ECMERRSTSR[ecm_instance] = R_ECM0_ERROR_SOURCE_BIT_MASK(ecm_source_idx);
        p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;
    }
}

/******************************************************************************************************************//**
 * @brief Release the error output from its reset value.
 *
 * After reset, ECMERROUTCTLR.ERROUT holds ERROROUT# at its initial, active level whatever the error status.  Writing
 * ERROUT = 1 together with the code value lets ERROROUT# follow the error status of the sources whose error output is
 * not masked (ECMERROMKR).  Writing ERROUT = 0 is ignored, so only a reset restores the initial value.
 *
 * @param[in] p_ctrl    Pointer to ECM instance of Control block
 *
 *********************************************************************************************************************/
static void r_ecm_prv_release_error_out (ecm_instance_ctrl_t * p_ctrl)
{
    p_ctrl->p_reg_ecm0->ECMWPCNTR     = R_ECM0_ECMWPCNTR_UNPROTECT;
    p_ctrl->p_reg_ecm0->ECMERROUTCTLR = ECM_PRV_ECMERROUTCTLR_RELEASE;
    p_ctrl->p_reg_ecm0->ECMWPCNTR     = R_ECM0_ECMWPCNTR_PROTECT;
}

/******************************************************************************************************************//**
 * @brief Enable the interrupt notification, internal reset and error output set in @ref ecm_cfg_t, and the error
 *        detection (ECMERRCTLR) of these sources.  Existing settings are kept.
 *
 * @param[in] p_ctrl    Pointer to ECM instance of Control block
 *
 *********************************************************************************************************************/
static void r_ecm_config_error_source (ecm_instance_ctrl_t * p_ctrl)
{
    ecm_cfg_t const * p_cfg = p_ctrl->p_cfg;
    uint8_t           ecm_instance;

    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_UNPROTECT;

    for (ecm_instance = 0U; ecm_instance < ECM_INSTANCE_MAX; ecm_instance++)
    {
        if (0U != p_cfg->int_notify[ecm_instance])
        {
            p_ctrl->p_reg_ecm0->ECMERRINCR[ecm_instance] |= p_cfg->int_notify[ecm_instance];
        }

        if (0U != p_cfg->internal_reset[ecm_instance])
        {
            p_ctrl->p_reg_ecm0->ECMERRRSTR[ecm_instance] |= p_cfg->internal_reset[ecm_instance];
        }

        /* ECMERROMKR = 1: the error output of the source is not masked. */
        if (0U != p_cfg->err_mask[ecm_instance])
        {
            p_ctrl->p_reg_ecm0->ECMERROMKR[ecm_instance] |= p_cfg->err_mask[ecm_instance];
        }

        /* A reaction has no effect while the error detection of its source is disabled. */
        uint32_t const detect_sources = p_cfg->int_notify[ecm_instance] | p_cfg->internal_reset[ecm_instance] |
                                        p_cfg->err_mask[ecm_instance];

        if (0U != detect_sources)
        {
            p_ctrl->p_reg_ecm0->ECMERRCTLR[ecm_instance] |= detect_sources;
        }
    }

    p_ctrl->p_reg_ecm0->ECMWPCNTR = R_ECM0_ECMWPCNTR_PROTECT;
}

#if ECM_CFG_PARAM_CHECKING_ENABLE

/******************************************************************************************************************//**
 * Parameter checking of R_ECM_Open.
 *
 * @param[in]   p_ctrl                    Pointer to control structure.
 * @param[in]   p_cfg                     Pointer to configuration structure. All elements of the structure must be
 *                                        set by user.
 *
 * @retval FSP_SUCCESS                    Input Parameters are Valid.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 *********************************************************************************************************************/
static fsp_err_t r_ecm_open_parameter_checking (ecm_instance_ctrl_t * p_ctrl, ecm_cfg_t const * const p_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(ECM_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);

    return FSP_SUCCESS;
}

#endif
