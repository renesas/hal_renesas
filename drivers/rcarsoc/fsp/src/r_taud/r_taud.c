/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_taud.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "TAUD" in ASCII, used to determine if channel is open. */
#define TAUD_OPEN                                     (0x54415544U)
#define TAUD_CLEAR                                    (0U)
#define TAUD_OVERFLOW_INTERRUPT_FUNCTION_CDR_VALUE    (65535U) // 0xFFFF
#define TAUD_CMOR_COS_Pos                             (6UL)    // COS (Bit 6)
#define TAUD_CMOR_STS_Pos                             (8UL)    // STS (Bit 8)
#define TAUD_CMOR_MAS_Pos                             (11UL)   // MAS (Bit 11)
#define TAUD_CMOR_CCS_Pos                             (12UL)   // CCS (Bit 12)
#define TAUD_CMOR_CKS_Pos                             (14UL)   // CKS (Bit 14)
#define TAUD_OVERFLOW_VALUE                           (0x10000U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void        r_taud_common_open(taud_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void        r_taud_hardware_initialize(taud_instance_ctrl_t * const p_instance_ctrl);
static uint32_t    r_taud_clock_frequency_get(taud_instance_ctrl_t * const p_instance_ctrl);
static void        r_taud_update_cdr_master(taud_instance_ctrl_t * const p_instance_ctrl);
static void        r_taud_update_cdr_independent(taud_instance_ctrl_t * const p_instance_ctrl);
static void        r_taud_update_cdr_slave(taud_instance_ctrl_t * const p_instance_ctrl);
static void        r_taud_update_cdr_slave_even(taud_instance_ctrl_t * const p_instance_ctrl);
static void        r_taud_update_cdr_slave_odd(taud_instance_ctrl_t * const p_instance_ctrl);
static inline bool r_taud_rsf_active_get(taud_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t   r_taud_channel_open(taud_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static fsp_err_t   r_taud_channel_close(taud_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t   r_taud_config_validate(timer_cfg_t const * const p_cfg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void taud_int_isr(taud_instance_ctrl_t *p_instance_ctrl); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* TAUD implementation of timer interface. */
const timer_api_t g_timer_on_taud =      /* PRQA S 1502 # Advisory R-2.8 */
{
    .open         = R_TAUD_Open,         /* PRQA S 3635 # Advisory R-17.12 */
    .start        = R_TAUD_Start,        /* PRQA S 3635 # Advisory R-17.12 */
    .stop         = R_TAUD_Stop,         /* PRQA S 3635 # Advisory R-17.12 */
    .enable       = R_TAUD_Enable,       /* PRQA S 3635 # Advisory R-17.12 */
    .disable      = R_TAUD_Disable,      /* PRQA S 3635 # Advisory R-17.12 */
    .reset        = R_TAUD_Reset,        /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet = R_TAUD_DutyCycleSet, /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet    = R_TAUD_PeriodSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet      = R_TAUD_InfoGet,      /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet    = R_TAUD_StatusGet,    /* PRQA S 3635 # Advisory R-17.12 */
    .close        = R_TAUD_Close,        /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet  = R_TAUD_CallbackSet   /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TAUD
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The TAUD implementation of the general timer can accept a taud_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful and timer has started.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 * @retval FSP_ERR_UNSUPPORTED           A channel configuration requires functionality unavailable on this device.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t              err             = FSP_SUCCESS;

    /* Validate all channel capabilities before changing any hardware or control blocks. */
    err = r_taud_config_validate(p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    taud_extended_cfg_t const * p_extend = (taud_extended_cfg_t const *) p_cfg->p_extend;

    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            timer_instance_t const * p_slave = p_extend->p_slave_channel_instances[index];

            if (NULL != p_slave)
            {
                err = r_taud_config_validate(p_slave->p_cfg);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
            }
        }
    }

    /* Open the current channel. */
    err = r_taud_channel_open(p_instance_ctrl, p_cfg);

    /* Return the error if the channel open operation fails. */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

#if ((BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ) && (BSP_FEATURE_TAUD_MAX_UNIT > (3U)))

    /* Interrupt select only available for TAUD Unit 3. */
    if (TAUD_UNIT3 == p_extend->taud_unit)
    {
        if (BSP_INTSEL_DISABLED != p_extend->intsel_irq_cfg)
        {
            R_BSP_IntSel_CfgEnable(p_extend->intsel_irq_cfg);
        }
    }
#endif                                 /* End of #if ((BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ) && (BSP_FEATURE_TAUD_MAX_UNIT > (3U))) */

    /* Initialize Slave Channel instances only for a Master Channel. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the control structure for the current Slave Channel instance. */
                taud_instance_ctrl_t * p_slave_channel_instance_ctrl =
                    (taud_instance_ctrl_t *) p_extend->p_slave_channel_instances[index]->p_ctrl;                        /* PRQA S 0316 # Advisory R-11.5 */

                /* Get the configuration structure for the current Slave Channel instance. */
                timer_cfg_t * p_slave_channel_instance_cfg =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                             (timer_cfg_t *) p_extend->p_slave_channel_instances[index] /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
                                                             ->p_cfg;

                /* Open the current Slave Channel instance. */
                err = r_taud_channel_open(p_slave_channel_instance_ctrl, p_slave_channel_instance_cfg);

                /* Roll back previously opened slaves. */
                if (FSP_SUCCESS != err)
                {
                    uint8_t rollback_index = index;

                    while (rollback_index > 0U)
                    {
                        rollback_index--;

                        timer_instance_t const * p_opened_slave = p_extend->p_slave_channel_instances[rollback_index];

                        if (NULL != p_opened_slave)
                        {
                            taud_instance_ctrl_t * p_opened_slave_ctrl =
                                (taud_instance_ctrl_t *) p_opened_slave->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

                            (void) r_taud_channel_close(p_opened_slave_ctrl);
                        }
                    }

                    /* Roll back the master opened by this invocation. */
                    (void) r_taud_channel_close(p_instance_ctrl);

                    return err;
                }
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note For Synchronous Operation Functions,
 *       only the Master Channel can be used to stop the Master Channel and its Slave Channels simultaneously.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Stop (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Stop Synchronous Operation for the Master Channel and its Slave Channels. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        /* Stop counter operations for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TAUDnTT = p_instance_ctrl->channels_mask;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable output for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TAUDnTOE &= (uint16_t) ~(p_instance_ctrl->output_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Stop Independent Channel Operation. */
    else if ((TAUD_CHANNEL_TYPE_INDEPENDENT == p_extend->channel_type) ||
             (TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function))
    {
        /* Stop counter operation for the current channel. */
        p_instance_ctrl->p_reg->TAUDnTT = (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662, 4491 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.6_UC1 */

        if (TAUD_OUTPUT_ENABLE == p_extend->output_enable)
        {
            /* Disable output for the current channel. */
            p_instance_ctrl->p_reg->TAUDnTOE &= (uint16_t) ~(1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }
    }
    else
    {
        /* Stopping a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note For Synchronous Operation Functions,
 *       only the Master Channel can be used to start the Master Channel and its Slave Channels simultaneously.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Start (timer_ctrl_t * const p_ctrl)                                           /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN(((TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 != p_extend->taud_function) &&
                      (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_2 != p_extend->taud_function)) ||
                     (((TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 == p_extend->taud_function) ||
                       (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_2 == p_extend->taud_function)) &&
                      (TAUD_REAL_TIME_OUTPUT_TRIGGER_GENERATED == p_extend->real_time_output_trigger)),
                     FSP_ERR_UNSUPPORTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Start Synchronous Operation for the Master Channel and its Slave Channels. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        /* Enable outputs for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TAUDnTOE |= p_instance_ctrl->output_mask;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the outputs of the Master Channel and its Slave Channels to the Low level. */
        p_instance_ctrl->p_reg->TAUDnTO &= (uint16_t) ~(p_instance_ctrl->output_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Start counter operations for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TAUDnTS = p_instance_ctrl->channels_mask;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Start Independent Channel Operation. */
    else if ((TAUD_CHANNEL_TYPE_INDEPENDENT == p_extend->channel_type) ||
             (TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function))
    {
        if (TAUD_OUTPUT_ENABLE == p_extend->output_enable)
        {
            /* Enable output for the current channel. */
            p_instance_ctrl->p_reg->TAUDnTOE |= (1U << p_instance_ctrl->p_cfg->channel);            /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */

            /* Set the output of the current channel to the Low level. */
            p_instance_ctrl->p_reg->TAUDnTO &= (uint16_t) ~(1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }

        /* Start counter operation for the current channel. */
        p_instance_ctrl->p_reg->TAUDnTS = (1U << (p_instance_ctrl->p_cfg->channel));                /* PRQA S 0662, 4491 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.6_UC1 */
    }
    else
    {
        /* Starting a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets the counter value to the current period, duty cycle.
 *
 * @note For Synchronous Operation Functions,
 *       only the Master Channel can be used to reset the Master Channel and its Slave Channels simultaneously.
 *       This function can not reset the counter when counter is stopped.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Reset (timer_ctrl_t * const p_ctrl)                                           /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* These functions cannot be forcibly restarted. */
    FSP_ERROR_RETURN(((TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_MEASUREMENT != p_extend->taud_function) &&
                      (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1 != p_extend->taud_function) &&
                      (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_2 != p_extend->taud_function) &&
                      (TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_JUDGMENT != p_extend->taud_function) &&
                      (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 != p_extend->taud_function) &&
                      (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_2 != p_extend->taud_function)) ||
                     (((TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 == p_extend->taud_function) ||
                       (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_2 == p_extend->taud_function)) &&
                      (TAUD_REAL_TIME_OUTPUT_TRIGGER_GENERATED == p_extend->real_time_output_trigger)),
                     FSP_ERR_UNSUPPORTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Check whether the target channel operation is currently active. */
    bool channel_in_use = false;

    /* Reset Synchronous Operation for the Master Channel and its Slave Channels. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        channel_in_use =
            (bool) (p_instance_ctrl->p_reg->TAUDnTE & p_instance_ctrl->channels_mask); /* PRQA S 0662, 4340, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */

        if (true == channel_in_use)
        {
            /* Stop counter operations for all synchronous channels. */
            p_instance_ctrl->p_reg->TAUDnTT = p_instance_ctrl->channels_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Restart counter operations for all synchronous channels. */
            p_instance_ctrl->p_reg->TAUDnTS = p_instance_ctrl->channels_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Reset Independent Channel Operation. */
    else if ((TAUD_CHANNEL_TYPE_INDEPENDENT == p_extend->channel_type) ||
             (TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function))
    {
        channel_in_use =
            (bool) (p_instance_ctrl->p_reg->TAUDnTE & (1U << p_instance_ctrl->p_cfg->channel) >> /* PRQA S 0662, 1891, 3397, 4340, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1, Advisory R-12.1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */
                    p_instance_ctrl->p_cfg->channel);

        if (true == channel_in_use)
        {
            /* Stop counter operation for the current channel. */
            p_instance_ctrl->p_reg->TAUDnTT = (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662, 4491 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.6_UC1 */

            /* Restart counter operation for the current channel. */
            p_instance_ctrl->p_reg->TAUDnTS = (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662, 4491 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.6_UC1 */
        }
    }
    else
    {
        /* Resetting a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_TAUD_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_TAUD_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                              void (                      * p_callback)(timer_callback_args_t * p_args),
                              void const * const            p_context,
                              timer_callback_args_t * const p_callback_memory)
{
    taud_instance_ctrl_t * p_ctrl = (taud_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_callback);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Store callback and context. */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets period value provided. If the timer is running, the period will be updated after the next counter overflow.
 * If the timer is stopped, this function resets the counter and updates the period.
 *
 * R_TAUD_PeriodSet only support for the following features:
 *         PWM Output Function (Master Channel),
 *         A/D Conversion Trigger Output Function Type 1 (Master Channel),
 *         Delay Pulse Output Function (Master Channel),
 *         Trigger Start PWM Output Function (Master Channel),
 *         External Event Count Function,
 *         Interrupt Request Signals Culling Function,
 *         Delay Count Function,
 *         Input Signal Width Judgment Function,
 *         One-Phase PWM Output Function (Lower Channel - Slave Odd),
 *         Real-Time Output Function Type 1 (Upper Channel - Channel that generates real-time output trigger),
 *         Input Pulse Interval Judgment Function,
 *         Simultaneous Rewrite Trigger Generation Function Type 1,
 *         Interval Timer Function,
 *         Input Interval Timer Function,
 *         Triangle PWM Output Function (Master Channel),
 *         Triangle PWM Output Function with Dead Time (Master Channel),
 *         A/D Conversion Trigger Output Function Type 2 (Master Channel),
 *         Complementary Modulation Output Function (Master Channel),
 *         Non-Complementary Modulation Output Function Type 2 (Master Channel).
 *
 * For External Event Count Function: This function is used to set the number of event count.
 *
 * For Input Signal Width Judgment Function: This function set value of TAUDnCDRm register.
 *
 * For Triangle PWM Output Function,
 *     Triangle PWM Output Function with Dead Time,
 *     A/D Conversion Trigger Output Function Type 2,
 *     Complementary Modulation Output Function,
 *     Non-Complementary Modulation Output Function Type 2: The valid range of period count is 0 to 131072.
 *
 * The Other Functions: The valid range of period count is 0 to 65536.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS                   Period value written successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The period count values was outside the range 0...65536.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period)                /* PRQA S 1505 # Advisory R-8.7 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN(((period <= TAUD_PERIOD_COUNT_MAX_CDR_X2) &&                              /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                      ((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) ||
                       (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function) ||
                       (TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function))) ||
                     ((period <= TAUD_PERIOD_COUNT_MAX_CDR_X1) &&
                      ((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
                       (TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_INTERVAL_TIMER == p_extend->taud_function) ||
                       (TAUD_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->taud_function) ||
                       (TAUD_FUNCTION_EXTERNAL_EVENT_COUNT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_INTERRUPT_REQUEST_SIGNAL_CULLING == p_extend->taud_function) ||
                       (TAUD_FUNCTION_DELAY_COUNT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_JUDGMENT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 == p_extend->taud_function) ||
                       (TAUD_FUNCTION_INPUT_PULSE_INTERVAL_JUDGMENT == p_extend->taud_function) ||
                       (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1 == p_extend->taud_function))),
                     FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* TAUDnCDRm value. */
    uint32_t cdr_value = (0U);

    if ((TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type) &&
        ((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) ||
         (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
         (TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) ||
         (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function)))
    {
        /* Set the period value for the Master channel. */
        cdr_value = period - 1U;
    }
    else if ((TAUD_FUNCTION_INTERVAL_TIMER == p_extend->taud_function) ||
             (TAUD_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->taud_function) ||
             (TAUD_FUNCTION_EXTERNAL_EVENT_COUNT == p_extend->taud_function) ||
             (TAUD_FUNCTION_INTERRUPT_REQUEST_SIGNAL_CULLING == p_extend->taud_function) ||
             (TAUD_FUNCTION_DELAY_COUNT == p_extend->taud_function) ||
             (TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_JUDGMENT == p_extend->taud_function) ||
             ((TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function) &&
              (TAUD_CHANNEL_TYPE_SLAVE_ODD == p_extend->channel_type)) ||
             ((TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1 == p_extend->taud_function) &&
              (TAUD_REAL_TIME_OUTPUT_TRIGGER_GENERATED == p_extend->real_time_output_trigger)) ||
             (TAUD_FUNCTION_INPUT_PULSE_INTERVAL_JUDGMENT == p_extend->taud_function) ||
             (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1 == p_extend->taud_function))
    {
        cdr_value = period - 1U;
    }
    else if ((TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type) &&
             ((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function) ||
              (TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) ||
              (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function) ||
              (TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function)))
    {
        cdr_value = (period >> 1U) - 1U;
    }
    else
    {
        /* The current feature or channel type configuration is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    /* Triggers a rewrite simultaneously. */
    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        /* Check if simultaneous rewrite enabling flag is not set. */
        if (false == r_taud_rsf_active_get(p_instance_ctrl))
        {
            /* Write to Data Register. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger simultaneous rewrite enabling state. */
            p_instance_ctrl->p_reg->TAUDnRDT = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);             /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }
        else
        {
            /* Return an error because a simultaneous rewrite is already in progress. */
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }
    else
    {
        /* Write to Data Register. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets duty cycle for the timer.
 *
 * R_TAUD_DutyCycleSet only support for the following features:
 *         PWM Output Function (Slave Channel),
 *         Non-Complementary Modulation Output Function Type 1 (Slave 2 Channel to Slave Channel 7),
 *         A/D Conversion Trigger Output Function Type 1 (Slave Channel),
 *         Delay Pulse Output Function (Slave Channel 1 and Slave Channel 3),
 *         Trigger Start PWM Output Function (Slave Channel),
 *         Clock Divide Function (Independent Channel),
 *         Triangle PWM Output Function (Slave Channel),
 *         Triangle PWM Output Function With Dead Time (Slave Even Channel and Slave Odd Channel),
 *         A/D Conversion Trigger Output Function Type 2 (Slave Channel),
 *         Complementary Modulation Output Function (Slave Channel 2, 4, 6 for changing duty cycle;
 *                                                   Slave Channel 3, 5, 7 for changing the dead time),
 *         Non-Complementary Modulation Output Function Type 2 (Slave 2 Channel to Slave Channel 7).
 *
 * For the following functions:
 *         PWM Output Function,
 *         Non-Complementary Modulation Output Function Type 1,
 *         A/D Conversion Trigger Output Function Type 1,
 *         Delay Pulse Output Function,
 *         Trigger Start PWM Output Function;
 * the Slave Channel instance must be used as the p_ctrl input,
 *     and the valid range of duty cycle count is 0 to 65535.
 *
 * For the following functions:
 *         Triangle PWM Output Function,
 *         Triangle PWM Output Function with Dead Time,
 *         A/D Conversion Trigger Output Function Type 2,
 *         Complementary Modulation Output Function,
 *         Non-Complementary Modulation Output Function Type 2;
 * the Master Channel instance must be used as the p_ctrl input,
 *     and the pin parameter specifies the Slave Channel number.
 *
 * For Clock Divide Function:
 * The valid range of duty cycle count is 0 to 131072 when using the rising edge or falling edge.
 * The valid range of duty cycle count is 0 to 65536 when using both edges (selects low width measurement).
 *
 * For Complementary Modulation Output Function and Non-Complementary Modulation Output Function Type 2:
 * This function is also used to set the CDR value for Slave Channel 1.
 * However, the valid range of duty cycle count is 0 to 65535.
 *
 * For Complementary Modulation Output Function:
 * This function is also used to set the CDR value for Slave Channel 3, 5, 7 (Dead time setting).
 *
 * @note pin (Param in): Specifies the Slave Channel whose duty cycle will be updated.
 *                       The pin value represents the Slave Channel.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @retval FSP_SUCCESS                   Duty cycle updated successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT      The duty cycle count values was outside the range 0...65536.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 1505 # Advisory R-8.7 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                                     /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;                    /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* If the current instance is a Slave Channel or Clock Divide Function (Independent Channel). */
    if ((TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type) ||
        (TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function))
    {
        /* Check whether the current instance and feature combination is supported. */
        FSP_ERROR_RETURN((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) ||
                         ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 ==
                           p_extend->taud_function) &&
                          (2U <= p_extend->slave_ordinal_number)) ||
                         (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
                         ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
                          ((1U == p_extend->slave_ordinal_number) ||
                           (3U == p_extend->slave_ordinal_number))) ||
                         (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function) ||
                         (TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function),
                         FSP_ERR_UNSUPPORTED);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        /* Check whether duty_cycle_counts is within the valid range. */
        FSP_ERROR_RETURN((((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) || /* PRQA S 1880, 4521 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
                           ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 ==
                             p_extend->taud_function) &&
                            (2U <= p_extend->slave_ordinal_number)) ||
                           (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
                           ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
                            ((1U == p_extend->slave_ordinal_number) ||
                             (3U == p_extend->slave_ordinal_number))) ||
                           (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function)) &&
                          (duty_cycle_counts < TAUD_CDR_MAX)) ||
                         ((TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function) &&
                          ((((TAUD_INPUT_EDGE_RISING == p_extend->edge_type) ||
                             (TAUD_INPUT_EDGE_FALLING == p_extend->edge_type)) &&
                            (duty_cycle_counts <= (TAUD_CDR_MAX * 2U))) ||
                           ((TAUD_INPUT_EDGE_BOTH_MEASURE_LOW == p_extend->edge_type) &&
                            (duty_cycle_counts <= TAUD_CDR_MAX)))),
                         FSP_ERR_INVALID_ARGUMENT);                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    }

    /* If the current instance is a Master Channel. */
    else if ((TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type) && /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
             ((TAUD_FUNCTION_PWM_OUTPUT != p_extend->taud_function) &&
              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 != p_extend->taud_function) &&
              (TAUD_FUNCTION_DELAY_PULSE_OUTPUT != p_extend->taud_function) &&
              (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT != p_extend->taud_function)))
    {
        /* Return an error if the selected pin is the Master Channel. */
        FSP_ERROR_RETURN(pin != p_instance_ctrl->p_cfg->channel, FSP_ERR_UNSUPPORTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the channel number of the current Slave instance. */
                uint8_t slave_channel = p_extend->p_slave_channel_instances[index]->p_cfg->channel;

                if (slave_channel == pin)
                {
                    /* Get the extension data structure for the current Slave Channel instance. */
                    taud_extended_cfg_t * p_slave_channel_instance_extend =                                    /* PRQA S 3678 # Advisory R-8.13 */
                                                                            (taud_extended_cfg_t *) p_extend-> /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                                            p_slave_channel_instances[index]->p_cfg->
                                                                            p_extend;

                    /* Check whether the current instance and feature combination is supported. */
                    FSP_ERROR_RETURN(((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) &&
                                      ((TAUD_CHANNEL_TYPE_SLAVE_EVEN ==
                                        p_slave_channel_instance_extend->channel_type) ||
                                       (TAUD_CHANNEL_TYPE_SLAVE_ODD == p_slave_channel_instance_extend->channel_type))) ||
                                     (((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
                                       (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 ==
                                        p_extend->taud_function)) &&
                                      ((1U <= p_slave_channel_instance_extend->slave_ordinal_number) &&
                                       (7U >= p_slave_channel_instance_extend->slave_ordinal_number))) ||
                                     (TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function) ||
                                     (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function),
                                     FSP_ERR_UNSUPPORTED);                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

                    /* Check whether duty_cycle_counts is within the valid range. */
                    FSP_ERROR_RETURN(((duty_cycle_counts <= TAUD_CDR_MAX) && /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                                      (((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT != p_extend->taud_function) &&
                                        (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 !=
                                         p_extend->taud_function)) ||
                                       (1U != p_slave_channel_instance_extend->slave_ordinal_number))) ||
                                     ((duty_cycle_counts < TAUD_CDR_MAX) &&
                                      ((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
                                       (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 ==
                                        p_extend->taud_function)) &&
                                      (1U == p_slave_channel_instance_extend->slave_ordinal_number)),
                                     FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
                }
            }
        }
    }
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* TAUDnCDRm value. */
    uint32_t cdr_value = (0U);

    /* If the current instance is a Slave Channel or Clock Divide Function (Independent Channel). */
    if ((TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type) ||
        (TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function))
    {
        /* The pin parameter is not used when the current instance is a Slave Channel. */
        FSP_PARAMETER_NOT_USED(pin);

        if ((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) ||
            ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 == p_extend->taud_function) &&
             (2U <= p_extend->slave_ordinal_number)) ||
            (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
            (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function))
        {
            cdr_value = duty_cycle_counts;
        }
        else if ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
                 ((1U == p_extend->slave_ordinal_number) || (3U == p_extend->slave_ordinal_number)))
        {
            /* Set pulse width counts for reference signal or delay signal. */
            cdr_value = duty_cycle_counts;
        }
        else if (TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function)
        {
            if ((TAUD_INPUT_EDGE_RISING == p_extend->edge_type) || (TAUD_INPUT_EDGE_FALLING == p_extend->edge_type))
            {
                cdr_value = (duty_cycle_counts >> 1U) - 1U;
            }
            else if (TAUD_INPUT_EDGE_BOTH_MEASURE_LOW == p_extend->edge_type) /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
            {
                cdr_value = duty_cycle_counts - 1U;
            }                                                                 /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
        }
        else
        {
            /* The combination of the current instance and feature is not supported. */
            return FSP_ERR_UNSUPPORTED;
        }

        /* Triggers a rewrite simultaneously. */
        if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
        {
            /* Check if simultaneous rewrite enabling flag is not set. */
            if (false == r_taud_rsf_active_get(p_instance_ctrl))
            {
                /* Write to Data Register. */
                p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Trigger simultaneous rewrite enabling state. */
                p_instance_ctrl->p_reg->TAUDnRDT = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);             /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
            }
            else
            {
                /* Return an error because a simultaneous rewrite is already in progress. */
                return FSP_ERR_INVALID_HW_CONDITION;
            }
        }
        else
        {
            /* Write to Data Register. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* If the current instance is a Master Channel or Triangle PWM Output Function With Dead Time (Slave Even Channel). */
    else if ((TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type) &&
             ((TAUD_FUNCTION_PWM_OUTPUT != p_extend->taud_function) &&
              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 != p_extend->taud_function) &&
              (TAUD_FUNCTION_DELAY_PULSE_OUTPUT != p_extend->taud_function) &&
              (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT != p_extend->taud_function)))
    {
        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the channel number of the current Slave instance. */
                uint8_t slave_channel = p_extend->p_slave_channel_instances[index]->p_cfg->channel;

                if (slave_channel == pin)
                {
                    /* Get the control structure for the current Slave Channel instance. */
                    taud_instance_ctrl_t * p_slave_channel_instance_ctrl =
                        (taud_instance_ctrl_t *) p_extend->p_slave_channel_instances[index]->p_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */

                    /* Get the extension data structure for the current Slave Channel instance. */
                    taud_extended_cfg_t * p_slave_channel_instance_extend =                                    /* PRQA S 3678 # Advisory R-8.13 */
                                                                            (taud_extended_cfg_t *) p_extend-> /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                                            p_slave_channel_instances[index]->p_cfg->
                                                                            p_extend;

                    /* Get the CDR value of Master Channel. */
                    uint16_t master_cdr = p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    if (((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) &&
                         (TAUD_CHANNEL_TYPE_SLAVE_EVEN == p_slave_channel_instance_extend->channel_type)) ||
                        ((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) &&
                         ((2U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                          (4U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                          (6U == p_slave_channel_instance_extend->slave_ordinal_number))))
                    {
                        uint16_t slave_deadtime_channel = (uint16_t) pin + 1U;
                        uint16_t slave_deadtime_cdr     =
                            p_instance_ctrl->p_reg->TAUDnCDR[slave_deadtime_channel].TAUDnCDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        uint32_t period_counts  = (master_cdr + 1U) << 1U;                     /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
                        uint16_t deadtime_value = slave_deadtime_cdr + 1U;

                        /* Update TAUDmCDR value. */
                        if (0U == duty_cycle_counts)
                        {
                            cdr_value = period_counts >> 1U;
                        }
                        else if (duty_cycle_counts >= period_counts)
                        {
                            cdr_value = (0U);
                        }
                        else
                        {
                            cdr_value = (period_counts - duty_cycle_counts - deadtime_value) >> 1U;
                        }
                    }
                    else if (((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) &&
                              ((3U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (5U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (7U == p_slave_channel_instance_extend->slave_ordinal_number))) ||
                             ((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) &&
                              (TAUD_CHANNEL_TYPE_SLAVE_ODD == p_slave_channel_instance_extend->channel_type)))
                    {
                        /* Set the dead time. */
                        if (2U > duty_cycle_counts)
                        {
                            cdr_value = (0U);
                        }
                        else
                        {
                            cdr_value = (duty_cycle_counts - 1U);
                        }
                    }
                    else if ((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function) ||
                             (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function) ||
                             ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 ==
                               p_extend->taud_function) &&
                              ((2U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (3U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (4U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (5U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (6U == p_slave_channel_instance_extend->slave_ordinal_number) ||
                               (7U == p_slave_channel_instance_extend->slave_ordinal_number))))
                    {
                        uint32_t period_counts = (master_cdr + 1U) << 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */

                        /* Set CDRm value based on duty cycle counts. */
                        if ((0U) == duty_cycle_counts)
                        {
                            cdr_value = period_counts >> 1U; // Duty cycle = 0%
                        }
                        else if (duty_cycle_counts >= period_counts)
                        {
                            cdr_value = 0U;                  // Duty cycle = 100%
                        }
                        else
                        {
                            cdr_value = (period_counts - duty_cycle_counts) >> 1U;
                        }
                    }
                    else if (((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
                              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 ==
                               p_extend->taud_function)) &&
                             (1U == p_slave_channel_instance_extend->slave_ordinal_number))
                    {
                        /* Update TAUDmCDR value. */
                        cdr_value = duty_cycle_counts;
                    }
                    else
                    {
                        /* The combination of the current instance and feature is not supported. */
                        return FSP_ERR_UNSUPPORTED;
                    }

                    /* Triggers a rewrite simultaneously. */
                    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_slave_channel_instance_extend->simultaneous_rewrite)
                    {
                        /* Check if simultaneous rewrite enabling flag is not set. */
                        if (false == r_taud_rsf_active_get(p_slave_channel_instance_ctrl))
                        {
                            /* Write to Data Register. */
                            p_slave_channel_instance_ctrl->p_reg->TAUDnCDR[slave_channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                     (uint16_t)
                                                                                                     cdr_value;

                            /* Trigger simultaneous rewrite enabling state. */
                            p_slave_channel_instance_ctrl->p_reg->TAUDnRDT = (uint16_t) (1U << slave_channel); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
                        }
                        else
                        {
                            /* Return an error because a simultaneous rewrite is already in progress. */
                            return FSP_ERR_INVALID_HW_CONDITION;
                        }
                    }
                    else
                    {
                        /* Write to Data Register. */
                        p_slave_channel_instance_ctrl->p_reg->TAUDnCDR[slave_channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
                else
                {
                    /* Skip if the Slave Channel does not match the pin parameter. */
                }
            }
        }
    }
    else
    {
        /* The current channel type configuration is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get timer information and store it in provided pointer p_info.
 *
 * R_TAUD_InfoGet only support for the following features:
 *         PWM Output Function (Master Channel),
 *         A/D Conversion Trigger Output Function Type 1 (Master Channel),
 *         Trigger Start PWM Output Function (Master Channel),
 *         Interval Timer Function,
 *         Input Interval Timer Function,
 *         Clock Divide Function,
 *         External Event Count Function,
 *         Interrupt Request Signals Culling Function,
 *         One-Phase PWM Output Function (Lower Channel - Slave Odd),
 *         Delay Count Function,
 *         Non-Complementary Modulation Output Function Type 2 (Master Channel, Slave Channel 1),
 *         Input Pulse Interval Judgment Function,
 *         Input Signal Width Judgment Function,
 *         Delay Pulse Output Function,
 *         Triangle PWM Output Function (Master Channel),
 *         Triangle PWM Output Function with Dead Time (Master Channel),
 *         Complementary Modulation Output Function (Master Channel, Slave Channel 1),
 *         A/D Conversion Trigger Output Function Type 2 (Master Channel),
 *         Offset Trigger Output Function (Master Channel),
 *         Simultaneous Rewrite Trigger Generation Function Type 1.
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                   Period, count direction, frequency written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_info or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)            /* PRQA S 1505 # Advisory R-8.7 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_info);                                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint32_t          period_counts   = (0U);
    timer_direction_t count_direction = TIMER_DIRECTION_DOWN;

    /* Get Channel Data Register value. */
    uint16_t cdr_value = p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (((TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function) ||
         (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function) ||
         (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function) ||
         (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 == p_extend->taud_function)) &&
        (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type))
    {
        /* Take the period info from Master channel. */
        period_counts   = cdr_value + 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if (TAUD_FUNCTION_CLOCK_DIVIDE == p_extend->taud_function)
    {
        if ((TAUD_INPUT_EDGE_RISING == p_extend->edge_type) || (TAUD_INPUT_EDGE_FALLING == p_extend->edge_type))
        {
            period_counts = (cdr_value + 1U) << 1U;                       /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        }
        else if (TAUD_INPUT_EDGE_BOTH_MEASURE_LOW == p_extend->edge_type) /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
        {
            period_counts = cdr_value + 1U;                               /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        } /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */

        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if ((TAUD_FUNCTION_INTERVAL_TIMER == p_extend->taud_function) ||
             (TAUD_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->taud_function) ||
             (TAUD_FUNCTION_EXTERNAL_EVENT_COUNT == p_extend->taud_function) ||
             (TAUD_FUNCTION_INTERRUPT_REQUEST_SIGNAL_CULLING == p_extend->taud_function) ||
             ((TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT == p_extend->taud_function) &&
              (TAUD_CHANNEL_TYPE_SLAVE_ODD == p_extend->channel_type)) ||
             (TAUD_FUNCTION_DELAY_COUNT == p_extend->taud_function) ||
             (TAUD_FUNCTION_INPUT_PULSE_INTERVAL_JUDGMENT == p_extend->taud_function) ||
             (TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_JUDGMENT == p_extend->taud_function) ||
             (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1 == p_extend->taud_function))
    {
        period_counts   = cdr_value + 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
             ((TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type) ||
              ((TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type) && (2U == p_extend->slave_ordinal_number))))
    {
        period_counts   = cdr_value + 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
             (TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type) && (2U != p_extend->slave_ordinal_number))
    {
        period_counts   = cdr_value;
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if (((TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function) ||
              (TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME == p_extend->taud_function) ||
              (TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
              (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function) ||
              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function)) &&
             (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type))
    {
        period_counts   = (cdr_value + 1U) << 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if (((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) ||
              (TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function)) &&
             ((1U) == p_extend->slave_ordinal_number))
    {
        period_counts   = cdr_value;
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else if ((TAUD_FUNCTION_OFFSET_TRIGGER_OUTPUT == p_extend->taud_function) &&
             (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type))
    {
        period_counts   = cdr_value + 1U; /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */
        count_direction = TIMER_DIRECTION_UP;
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Store period counts. */
    p_info->period_counts = period_counts;

    /* Store count direction. */
    p_info->count_direction = count_direction;

    /* Store clock frequency. */
    p_info->clock_frequency = r_taud_clock_frequency_get(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in provided pointer p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_status);                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Get counter state. */
    p_status->state =
        ((p_instance_ctrl->p_reg->TAUDnTE & (1U << p_instance_ctrl->p_cfg->channel)) >                                /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
         0U ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);                                                            /* PRQA S 3396 # Advisory R-12.1 */

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->TAUDnCNT[p_instance_ctrl->p_cfg->channel].TAUDnCNT;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get simultaneous rewrite state of channel (RSF value). */
    p_status->is_rsf_active = (bool) ((p_instance_ctrl->p_reg->TAUDnRSF & (1U << p_instance_ctrl->p_cfg->channel)) >> /* PRQA S 0662, 1891, 4340, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */
                                      p_instance_ctrl->p_cfg->channel);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops counter, disables output pins, and clears internal driver data.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Close (timer_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t              err             = FSP_SUCCESS;

    /* Close the current channel. */
    err = r_taud_channel_close(p_instance_ctrl);

    /* Return the error if the channel close operation fails. */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Deinitialize Slave Channel instances only for a Master Channel. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the control structure for the current Slave Channel instance. */
                taud_instance_ctrl_t * p_slave_channel_instance_ctrl =
                    (taud_instance_ctrl_t *) p_extend->p_slave_channel_instances[index]->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

                /* Close the current Slave Channel instance. */
                err = r_taud_channel_close(p_slave_channel_instance_ctrl);

                /* Return immediately if closing the current Slave Channel instance fails. */
                FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
            }
        }
    }
    else
    {
        /* No operation is required for non-Master Channel. */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set the pulse delay for the output pin signal.
 *
 * R_TAUD_PulseOutputDelay only support for the following features:
 *         One-Shot Pulse Output Function,
 *         Delay Pulse Output Function (Slave Channel 2).
 *
 * @retval FSP_SUCCESS                   Set the pulse delay successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The pulse delay counts is out of range.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The functions is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_PulseOutputDelay (timer_ctrl_t * const p_ctrl, uint32_t const delay_counts)   /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

    FSP_ERROR_RETURN((TAUD_FUNCTION_ONE_SHOT_PULSE_OUTPUT == p_extend->taud_function) ||
                     ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
                      (TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type) &&
                      (2U == p_extend->slave_ordinal_number)),
                     FSP_ERR_UNSUPPORTED);                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    FSP_ERROR_RETURN(((delay_counts > TAUD_CDR_MIN) && (delay_counts < TAUD_CDR_MAX)) || /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                     ((TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function) &&
                      (TAUD_CDR_MIN < delay_counts) && (delay_counts < p_instance_ctrl->p_cfg->period_counts)),
                     FSP_ERR_INVALID_ARGUMENT);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Used for One-Shot Pulse Output Function and Delay Pulse Output Function when simultaneous rewrite is enabled. */
    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        /* Current status of timer. */
        timer_status_t current_status =
        {
            .counter       = 0U,
            .state         = TIMER_STATE_STOPPED,
            .is_rsf_active = false
        };

        /* Update current status of simultaneous rewrite. */
        (void) R_TAUD_StatusGet(p_instance_ctrl, &current_status);

        /* Check if simultaneous rewrite enabling flag is not set. */
        if (false == current_status.is_rsf_active)
        {
            /* Set pulse delay counts into Channel Data register. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) (delay_counts - 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger simultaneous rewrite enabling state. */
            p_instance_ctrl->p_reg->TAUDnRDT = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);                       /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */

            /* Update pulse delay counts for instance. */
            p_extend->delay_counts = delay_counts;
        }
        else
        {
            /* Return an error because a simultaneous rewrite is already in progress. */
            err = FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    /* Used for One-Pulse Output Function, One-Shot Pulse Output Function, and Delay Pulse Output Function
     * when simultaneous rewrite is disabled. */
    else
    {
        /* Set pulse delay counts into Channel Data register. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) (delay_counts - 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Update pulse delay counts for instance. */
        p_extend->delay_counts = delay_counts;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set the pulse width for the output signal.
 *
 * R_TAUD_PulseWidthSet only support for the following features:
 *         One-Shot Pulse Output Function,
 *         One-Pulse Output Function,
 *         Offset Trigger Output Function (Slave Channel).
 *
 * @retval FSP_SUCCESS                   Set the pulse width successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The width count is out of range.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The functions is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_PulseWidthSet (timer_ctrl_t * const p_ctrl, uint32_t const width_counts)      /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

    FSP_ERROR_RETURN((TAUD_FUNCTION_ONE_SHOT_PULSE_OUTPUT == p_extend->taud_function) ||
                     (TAUD_FUNCTION_ONE_PULSE_OUTPUT == p_extend->taud_function) ||
                     ((TAUD_FUNCTION_OFFSET_TRIGGER_OUTPUT == p_extend->taud_function) &&
                      (TAUD_CHANNEL_TYPE_SLAVE == p_extend->channel_type)),
                     FSP_ERR_UNSUPPORTED);                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(width_counts < TAUD_CDR_MAX, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1880, 3432 # DP_MSR_R-10.4_UC1, DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Used for One-Shot Pulse Output Function when simultaneous rewrite is enabled. */
    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        /* Current status of timer. */
        timer_status_t current_status =
        {
            .counter       = 0U,
            .state         = TIMER_STATE_STOPPED,
            .is_rsf_active = false
        };

        /* Update current status of simultaneous rewrite. */
        (void) R_TAUD_StatusGet(p_instance_ctrl, &current_status);

        /* Check if simultaneous rewrite enabling flag is not set. */
        if (false == current_status.is_rsf_active)
        {
            /* Set pulse width counts into Channel Data register. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) width_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger simultaneous rewrite enabling state. */
            p_instance_ctrl->p_reg->TAUDnRDT = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);                /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */

            /* Update pulse width counts for instance. */
            p_extend->width_counts = width_counts;
        }
        else
        {
            /* Return an error because a simultaneous rewrite is already in progress. */
            err = FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    /* Used for One-Pulse Output Function and One-Shot Pulse Output Function when simultaneous rewrite is disabled. */
    else
    {
        /* Set pulse width counts into Channel Data register. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) width_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Update pulse width counts for instance. */
        p_extend->width_counts = width_counts;
    }

    return err;
}

/*******************************************************************************************************************//**
 * This function is used to clear counter overflow occurrence flag.
 *
 * R_TAUD_Clear only support for the following features:
 *         Input Signal Width Measurement Function,
 *         Input Pulse Interval Measurement Function,
 *         Offset Trigger Output Function (Master Channel).
 *
 * @retval FSP_SUCCESS                   Counter overflow occurrence flag is updated successfully.
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_Clear (timer_ctrl_t * const p_ctrl)                                           /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN((TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_MEASUREMENT == p_extend->taud_function) ||
                     (TAUD_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT == p_extend->taud_function) ||
                     ((TAUD_FUNCTION_OFFSET_TRIGGER_OUTPUT == p_extend->taud_function) &&
                      (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)),
                     FSP_ERR_UNSUPPORTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t overflow_occurs = (0U);

    /* Get overflow status. */
    overflow_occurs = p_instance_ctrl->p_reg->TAUDnCSR[p_instance_ctrl->p_cfg->channel].TAUDnCSR_b.TAUDnOVF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update when overflow occurs. */
    if (1U == overflow_occurs)
    {
        /* Clear the overflow flag. */
        if ((TAUD_OVERFLOW_MANUAL_CLEAR == p_extend->overflow_timing) ||
            (TAUD_OVERFLOW_COUNT_STOP_MANUAL_CLEAR == p_extend->overflow_timing))
        {
            p_instance_ctrl->p_reg->TAUDnCSC[p_instance_ctrl->p_cfg->channel].TAUDnCSC_b.TAUDnCLOV = (1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set input edge of TAUDnTTINm input signal
 *
 * R_TAUD_InputEdgeSet only support for the following features:
 *         Input Position Detection Function,
 *         Input Interval Timer Function,
 *         Input Pulse Interval Measurement Function,
 *         Real-Time Output Function Type 2 (Upper Channel - Channel that generates real-time output trigger).
 *
 * @retval FSP_SUCCESS                   Input edge is set successfully.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_ASSERTION             p_instance_ctrl or p_extend is NULL.
 * @retval FSP_ERR_UNSUPPORTED           The function is not supported for feature.
 * @retval FSP_ERR_INVALID_ARGUMENT      The input_edge is out of range.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_InputEdgeSet (timer_ctrl_t * const p_ctrl, taud_input_edge_t const input_edge) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;  /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN((TAUD_FUNCTION_INPUT_POSITION_DETECTION == p_extend->taud_function) ||
                     (TAUD_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->taud_function) ||
                     (TAUD_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT == p_extend->taud_function) ||
                     ((TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_2 == p_extend->taud_function) &&
                      (TAUD_REAL_TIME_OUTPUT_TRIGGER_GENERATED == p_extend->real_time_output_trigger)),
                     FSP_ERR_UNSUPPORTED);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    FSP_ERROR_RETURN(TAUD_INPUT_EDGE_BOTH_MEASURE_HIGH != input_edge, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#else
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    if (input_edge != p_extend->edge_type)
    {
        /* Set type of valid edge detection for input signal. */
        p_instance_ctrl->p_reg->TAUDnCMUR[p_instance_ctrl->p_cfg->channel].TAUDnCMUR_b.TAUDnTIS = input_edge; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the real-time output level to TAUDnTTOUTm (TRO register setting).
 *
 * R_TAUD_OutputLevelSet only support for the following features:
 *         Real-Time Output Function Type 2,
 *         Real-Time Output Function Type 1,
 *         Complementary Modulation Output Function (Slave Channel 2 to Slave Channel 7).
 *
 * @retval FSP_SUCCESS                   Real-time output level is set successfully.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_ASSERTION             p_instance_ctrl or p_extend is NULL.
 * @retval FSP_ERR_UNSUPPORTED           The function is not supported for feature.
 * @retval FSP_ERR_INVALID_ARGUMENT      The real-time output level is not valid.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_OutputLevelSet (timer_ctrl_t * const                p_ctrl,                                     /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                 taud_real_time_output_level_t const real_time_output_level)
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                                    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;                   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* This TME register setting is valid when TRE register is set to 1. */
    FSP_ERROR_RETURN(TAUD_REAL_TIME_OUTPUT_ENABLE == p_extend->real_time_output, FSP_ERR_UNSUPPORTED);           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_REAL_TIME_OUTPUT_LEVEL_HIGH >= real_time_output_level, FSP_ERR_INVALID_ARGUMENT);      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Sets a value which is output to TAUDnTTOUTm. */
    p_instance_ctrl->p_reg->TAUDnTRO =                                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTRO &                           /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
                                                    ~(1U << p_instance_ctrl->p_cfg->channel)) |                  /* PRQA S 1821, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
                                                   (real_time_output_level << p_instance_ctrl->p_cfg->channel)); /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables/disables modulation output for timer output and real-time output of channel m (TME register setting).
 *
 * R_TAUD_ModulationSet only support for the following features:
 *         Complementary Modulation Output Function (Slave Channel 2 to Slave Channel 7).
 *
 * @retval FSP_SUCCESS                   Modulation output is set successfully.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_ASSERTION             p_instance_ctrl or p_extend is NULL.
 * @retval FSP_ERR_UNSUPPORTED           The function is not supported for feature.
 * @retval FSP_ERR_INVALID_ARGUMENT      The modulation output setting is not valid.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_ModulationSet (timer_ctrl_t * const p_ctrl, taud_modulation_t const modulation) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* This TME register setting is valid when TOE, TRE registers are set to 1. */
    FSP_ERROR_RETURN((TAUD_OUTPUT_ENABLE == p_extend->output_enable) &&
                     (TAUD_REAL_TIME_OUTPUT_ENABLE == p_extend->real_time_output),
                     FSP_ERR_UNSUPPORTED);                                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    FSP_ERROR_RETURN(TAUD_MODULATION_ENABLE >= modulation, FSP_ERR_INVALID_ARGUMENT);                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Enables/disables the modulation output. */
    p_instance_ctrl->p_reg->TAUDnTME =                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTME &               /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
                                                    ~(1U << p_instance_ctrl->p_cfg->channel)) |      /* PRQA S 1821, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
                                                   (modulation << p_instance_ctrl->p_cfg->channel)); /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the dead time output level (TDL register setting).
 *
 * R_TAUD_DeadTimeOutputLevelSet only support for the following features:
 *         Complementary Modulation Output Function (Slave Channel 2 to Slave Channel 7).
 *
 * @retval FSP_SUCCESS                   Dead time output level is set successfully.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_ASSERTION             p_instance_ctrl or p_extend is NULL.
 * @retval FSP_ERR_UNSUPPORTED           The function is not supported for feature.
 * @retval FSP_ERR_INVALID_ARGUMENT      The dead time output level is not valid.
 **********************************************************************************************************************/
fsp_err_t R_TAUD_DeadTimeOutputLevelSet (timer_ctrl_t * const p_ctrl, taud_add_deadtime_t const add_deadtime_phase) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    taud_instance_ctrl_t * p_instance_ctrl = (taud_instance_ctrl_t *) p_ctrl;                                       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;                      /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* This TDL register setting is valid when TOE, TOM, TOC, TDE registers are set to 1. */
    FSP_ERROR_RETURN((TAUD_OUTPUT_ENABLE == p_extend->output_enable) &&
                     (TAUD_OUTPUT_MODE_SYNCHRONOUS == p_extend->output_mode) &&
                     (TAUD_OUTPUT_OPERATING_MODE_2 == p_extend->output_operating) &&
                     (TAUD_DEADTIME_OPERATION_ENABLED == p_extend->deadtime_operation),
                     FSP_ERR_UNSUPPORTED);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    FSP_ERROR_RETURN(TAUD_ADD_DEADTIME_REVERSE_PHASE >= add_deadtime_phase, FSP_ERR_INVALID_ARGUMENT);       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Select the phase in which dead time is added (normal/reverse phase). */
    p_instance_ctrl->p_reg->TAUDnTDL =                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTDL &                       /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
                                                    ~(1U << p_instance_ctrl->p_cfg->channel)) |              /* PRQA S 1821, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
                                                   (add_deadtime_phase << p_instance_ctrl->p_cfg->channel)); /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup TAUD)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Checks one channel's TAUD configuration against the device's hardware capabilities.
 *
 * Validates the requested function, count clock, start trigger, operating mode, and MD0 bit.
 * On X5H, external TTIN input is unavailable and one-shot masters require software triggers.
 *
 * R_TAUD_Open() calls this for the selected channel and each slave before hardware initialization.
 * These checks remain enabled when TAUD_CFG_PARAM_CHECKING_ENABLE is 0.
 *
 * @param[in]  p_cfg                   Timer configuration with p_extend pointing to taud_extended_cfg_t.
 *
 * @retval     FSP_SUCCESS             The configuration passes the device capability checks.
 * @retval     FSP_ERR_ASSERTION       The configuration or extension pointer is NULL.
 * @retval     FSP_ERR_UNSUPPORTED     A requested capability or mode/trigger setting is unsupported.
 **********************************************************************************************************************/
static fsp_err_t r_taud_config_validate (timer_cfg_t const * const p_cfg)
{
    FSP_ERROR_RETURN(NULL != p_cfg, FSP_ERR_ASSERTION);
    FSP_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_ASSERTION);

    taud_extended_cfg_t const * p_extend = (taud_extended_cfg_t const *) p_cfg->p_extend;
    uint32_t const             function = (uint32_t) p_extend->taud_function;

    FSP_ERROR_RETURN((function < 32U) &&
                     (0U != (BSP_FEATURE_TAUD_SUPPORTED_FUNCTION_MASK & (1UL << function))),
                     FSP_ERR_UNSUPPORTED);

#if (0U == BSP_FEATURE_TAUD_HAS_EXTERNAL_INPUT)
    /* External TTIN edges and the reserved count-clock selection are unavailable. */
    FSP_ERROR_RETURN((TAUD_COUNT_CLOCK_OPERATION_CLOCK == p_extend->count_clk) ||
                     (TAUD_COUNT_CLOCK_MASTER_INTERRUPT == p_extend->count_clk),
                     FSP_ERR_UNSUPPORTED);

    switch (p_extend->trigger_type)
    {
        case TAUD_TRIGGER_SOFTWARE:
        case TAUD_TRIGGER_SIMULTANEOUS_REWRITE:
        case TAUD_TRIGGER_MASTER_INT:
        case TAUD_TRIGGER_UPPER_INT:
        case TAUD_TRIGGER_DEAD_TIME_OUTPUT:
        case TAUD_TRIGGER_UP_DOWN_OUTPUT:
        {
            break;
        }

        default:
        {
            return FSP_ERR_UNSUPPORTED;
        }
    }

    /* These are the operating modes used by the functions in HWUM Table 168.12. */
    switch (p_extend->operating_mode)
    {
        case TAUD_MODE_INTERVAL_TIMER_MODE:
        case TAUD_MODE_EVENT_COUNT_MODE:
        case TAUD_MODE_ONE_COUNT_MODE:
        case TAUD_MODE_COUNT_UP_DOWN_MODE:
        case TAUD_MODE_PULSE_ONECOUNT_MODE:
        {
            break;
        }

        default:
        {
            return FSP_ERR_UNSUPPORTED;
        }
    }

    /* mode_config is written to TAUDnCMORm.MD0, so it must be 0 or 1.
     * Event-count and count-up/down modes require MD0 = 0.
     */
    FSP_ERROR_RETURN(((uint32_t) p_extend->mode_config <= 1U) &&
                     (((TAUD_MODE_EVENT_COUNT_MODE != p_extend->operating_mode) &&
                       (TAUD_MODE_COUNT_UP_DOWN_MODE != p_extend->operating_mode)) ||
                      (0U == (uint32_t) p_extend->mode_config)),
                     FSP_ERR_UNSUPPORTED);

    /* X5H one-shot pulse output requires a software-triggered master.
     * Its slaves can still start from the master's internal interrupt.
     */
    FSP_ERROR_RETURN((TAUD_FUNCTION_ONE_SHOT_PULSE_OUTPUT != p_extend->taud_function) ||
                     (TAUD_CHANNEL_TYPE_MASTER != p_extend->channel_type) ||
                     (TAUD_TRIGGER_SOFTWARE == p_extend->trigger_type),
                     FSP_ERR_UNSUPPORTED);
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_taud_common_open (taud_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Set base address of TAUD module. */
    uint32_t base_address;

    switch (p_extend->taud_unit)
    {
        case TAUD_UNIT1:
        {
            base_address = (uint32_t) R_TAUD1; /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
            break;
        }

#if (BSP_FEATURE_TAUD_MAX_UNIT > (2U))
        case TAUD_UNIT2:
        {
            base_address = (uint32_t) R_TAUD2; /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
            break;
        }
#endif                                         /* End of #if (BSP_FEATURE_TAUD_MAX_UNIT > (2U)) */

#if (BSP_FEATURE_TAUD_MAX_UNIT > (3U))
        case TAUD_UNIT3:
        {
            base_address = (uint32_t) R_TAUD3; /* PRQA S 0329 # Advisory R-11.4 */
            break;
        }
#endif                                         /* End of #if (BSP_FEATURE_TAUD_MAX_UNIT > (3U)) */

        /* Case of TAUD_UNIT0. */
        default:
        {
            base_address = (uint32_t) R_TAUD0; /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
            break;
        }
    }

    /* Set Base address of TAUD module. */
    p_instance_ctrl->p_reg = (R_TAUD_Type *) base_address; /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the TAUD.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 **********************************************************************************************************************/
static void r_taud_hardware_initialize (taud_instance_ctrl_t * const p_instance_ctrl)
{
    /* Save pointer to configuration structure. */
    timer_cfg_t * p_cfg = (timer_cfg_t *) p_instance_ctrl->p_cfg;             /* PRQA S 0311, 3678 # DP_MSR_R-11.8_UC1, Advisory R-8.13 */

    /* Save pointer to extended configuration structure. */
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* TAUDnCMORm value. */
    uint16_t cmor_value = (0U);

    /* Set Prescaler Clock. */
    switch (p_extend->operation_clk)
    {
        case TAUD_CLOCK_CK1:
        {
            p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS1 = p_extend->clk_div; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
            break;
        }

        case TAUD_CLOCK_CK2:
        {
            p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS2 = p_extend->clk_div; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
            break;
        }

        case TAUD_CLOCK_CK3:
        {
            p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS3 = p_extend->clk_div;                   /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
            p_instance_ctrl->p_reg->TAUDnBRS             = (uint8_t) (p_extend->baudrate - 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Case of TAUD_CLOCK_CK0. */
        default:
        {
            p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS0 = p_extend->clk_div; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
            break;
        }
    }

    /* Set Operation Clock. */
    cmor_value |= (p_extend->operation_clk << TAUD_CMOR_CKS_Pos); /* PRQA S 1851, 4434, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set Count Clock. */
    cmor_value |= (p_extend->count_clk << TAUD_CMOR_CCS_Pos);     /* PRQA S 1851, 4434, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set channel for synchronous operation. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        cmor_value |= (1U << TAUD_CMOR_MAS_Pos);                    /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    }

    /* Set external start trigger type. */
    cmor_value |= (p_extend->trigger_type << TAUD_CMOR_STS_Pos);    /* PRQA S 1851, 4434, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Specifies the timing for updating capture register and overflow flag. */
    cmor_value |= (p_extend->overflow_timing << TAUD_CMOR_COS_Pos); /* PRQA S 1851, 4434, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set operating mode. */
    cmor_value |= ((uint16_t) p_extend->operating_mode | (uint16_t) p_extend->mode_config);

    /* Write setting data to TAUDnCMORm register. */
    p_instance_ctrl->p_reg->TAUDnCMOR[p_cfg->channel].TAUDnCMOR = cmor_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set Channel Data Register value. */
    switch (p_extend->channel_type)
    {
        /* Set Channel Data Register value. */
        case TAUD_CHANNEL_TYPE_MASTER:
        {
            r_taud_update_cdr_master(p_instance_ctrl);
            break;
        }

        case TAUD_CHANNEL_TYPE_SLAVE:
        {
            r_taud_update_cdr_slave(p_instance_ctrl);
            break;
        }

        case TAUD_CHANNEL_TYPE_SLAVE_EVEN:
        {
            r_taud_update_cdr_slave_even(p_instance_ctrl);
            break;
        }

        case TAUD_CHANNEL_TYPE_SLAVE_ODD:
        {
            r_taud_update_cdr_slave_odd(p_instance_ctrl);
            break;
        }

        /* Case of TAUD_CHANNEL_TYPE_INDEPENDENT. */
        default:
        {
            r_taud_update_cdr_independent(p_instance_ctrl);
            break;
        }
    }

    /* Set type of valid edge detection for input signal. */
    p_instance_ctrl->p_reg->TAUDnCMUR[p_cfg->channel].TAUDnCMUR_b.TAUDnTIS = p_extend->edge_type; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */

    /* Set Channel Output Mode register. */
    if (TAUD_OUTPUT_ENABLE == p_extend->output_enable)
    {
        /* Configure the Synchronous Operation output_mask for Master Channel. */
        if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
        {
            /* Add the current Master Channel output to the Synchronous Operation output_mask. */
            p_instance_ctrl->output_mask |= (uint16_t) (1U << (p_cfg->channel)); /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
        }
        else
        {
            /* No Synchronous Operation output_mask configuration is required for non-Master Channel. */
        }

        /* Set enables/disables independent channel output mode. */
        p_instance_ctrl->p_reg->TAUDnTOE |= (1U << p_cfg->channel); /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */

        /* Specifies Channel Output Mode. */
        if (TAUD_OUTPUT_MODE_INDEPENDENT == p_extend->output_mode)
        {
            p_instance_ctrl->p_reg->TAUDnTOM &= (uint16_t) ~(1U << p_cfg->channel);         /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }
        else
        {
            p_instance_ctrl->p_reg->TAUDnTOM |= (1U << p_cfg->channel);                     /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
        }

        /* Specifies Channel Output Configuration. */
        p_instance_ctrl->p_reg->TAUDnTOC |= (p_extend->output_operating << p_cfg->channel); /* PRQA S 0662, 1851, 4434, 4523, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

        /* Specifies an output logic. */
        if (TAUD_OUTPUT_LOGIC_DISABLED != p_extend->output_logic)
        {
            p_instance_ctrl->p_reg->TAUDnTOL |= (p_extend->output_logic << p_cfg->channel);                           /* PRQA S 0662, 1851, 4434, 4523, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */
        }

        /* Clear target TDE bit then write target value. */
        p_instance_ctrl->p_reg->TAUDnTDE =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTDE & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->deadtime_operation << p_cfg->channel));             /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Specifies the timing to add dead time during dead time output. */
        if (p_extend->taud_function == TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT)
        {
            p_instance_ctrl->p_reg->TAUDnTDM =                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                               (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTDM & /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */
                                                            ~(1U << p_cfg->channel)) |         /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
                                                           (1U << p_cfg->channel));
        }
        else
        {
            p_instance_ctrl->p_reg->TAUDnTDM &= (uint16_t) ~(1U << p_cfg->channel);                                   /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }

        /* Clear target TDL bit then write target value. */
        p_instance_ctrl->p_reg->TAUDnTDL =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTDL & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->add_deadtime_phase << p_cfg->channel));             /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Specifies a channel on which the real-time output trigger for channel m is generated. */
        p_instance_ctrl->p_reg->TAUDnTRE =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTRE & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->real_time_output << p_cfg->channel));               /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Sets a value which is output to TAUDTTOUTm. */
        p_instance_ctrl->p_reg->TAUDnTRO =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTRO & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->real_time_output_level << p_cfg->channel));         /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Enables/disables modulation output for timer output and real-time output of channel m. */
        p_instance_ctrl->p_reg->TAUDnTME =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTME & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->modulation << p_cfg->channel));                     /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */
    }
    else
    {
        /* Set enables/disables independent channel output mode. */
        p_instance_ctrl->p_reg->TAUDnTOE &= (uint16_t) ~(1U << p_cfg->channel);                                   /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
    }

    /* Specifies a channel on which the real-time output trigger for channel m is generated. */
    p_instance_ctrl->p_reg->TAUDnTRC =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (uint16_t) ((p_instance_ctrl->p_reg->TAUDnTRC & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                   (p_extend->real_time_output_trigger << p_cfg->channel));       /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

    /* Set Simultaneous Rewrite registers. */
    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        /* Enables simultaneous rewrite. */
        p_instance_ctrl->p_reg->TAUDnRDE |= (1U << p_cfg->channel);                                                   /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */

        /* Set a channel that controls a simultaneous rewrite trigger. */
        p_instance_ctrl->p_reg->TAUDnRDS =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnRDS & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->simultaneous_rewrite_channel << p_cfg->channel));   /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Set the timing for generating a simultaneous rewrite control signal. */
        p_instance_ctrl->p_reg->TAUDnRDM =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (uint16_t) ((p_instance_ctrl->p_reg->TAUDnRDM & ~(1U << p_cfg->channel)) | /* PRQA S 0662, 1821, 1891, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
                                                       (p_extend->simultaneous_rewrite_trigger << p_cfg->channel));   /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */

        /* Specifies whether the channel generates a simultaneous rewrite trigger signal or not. */
        if ((TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1 == p_extend->taud_function) ||
            (TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_2 == p_extend->taud_function))
        {
            p_instance_ctrl->p_reg->TAUDnRDC |= (uint16_t) (1U << p_cfg->channel);  /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }
        else
        {
            p_instance_ctrl->p_reg->TAUDnRDC &= (uint16_t) ~(1U << p_cfg->channel); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
        }
    }
    else
    {
        /* Disables simultaneous rewrite. */
        p_instance_ctrl->p_reg->TAUDnRDE &= (uint16_t) ~(1U << p_cfg->channel); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */
    }

    /* Configure Synchronous Operation masks for the current Master Channel. */
    if (TAUD_CHANNEL_TYPE_MASTER == p_extend->channel_type)
    {
        /* Add the Master Channel to the Synchronous Operation master_channel_mask. */
        p_instance_ctrl->master_channel_mask = (uint16_t) (1U << (p_cfg->channel)); /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */

        for (uint8_t index = 0U; index < TAUD_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the configuration structure for the current Slave Channel instance. */
                timer_cfg_t * p_slave_channel_instance_cfg =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                             (timer_cfg_t *) p_extend->p_slave_channel_instances[index] /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
                                                             ->p_cfg;

                /* Get the extension data structure for the current Slave Channel instance. */
                taud_extended_cfg_t * p_slave_channel_instance_extend =                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                                                        (taud_extended_cfg_t *) p_extend->              /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                                        p_slave_channel_instances[index]->p_cfg->
                                                                        p_extend;

                /* Add the Slave Channel to the Synchronous Operation slave_channels_mask. */
                p_instance_ctrl->slave_channels_mask |= (uint16_t) (1U << (p_slave_channel_instance_cfg->channel)); /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */

                /* Check whether output is enabled for the current Slave Channel. */
                if (TAUD_OUTPUT_ENABLE == p_slave_channel_instance_extend->output_enable)
                {
                    /* Add the current Slave Channel output to the Synchronous Operation output_mask. */
                    p_instance_ctrl->output_mask |= (uint16_t) (1U << (p_slave_channel_instance_cfg->channel)); /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
                }
            }
        }

        /* Add the Master Channel and Slave Channels to the Synchronous Operation channels_mask. */
        p_instance_ctrl->channels_mask = p_instance_ctrl->master_channel_mask | p_instance_ctrl->slave_channels_mask;
    }
    else
    {
        /* No operation is required for non-Master Channel. */
    }
}

/*******************************************************************************************************************//**
 * Calculates clock frequency of TAUD counter.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 *
 * @return     Clock frequency of the TAUD counter.
 **********************************************************************************************************************/
static uint32_t r_taud_clock_frequency_get (taud_instance_ctrl_t * const p_instance_ctrl)      /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint32_t clock_frequency = (0U);

    /* Get TAUD clock divider. */
    timer_source_div_t pclk_divisor = TIMER_SOURCE_DIV_1;

    switch (p_extend->operation_clk)
    {
        case TAUD_CLOCK_CK1:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS1; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        case TAUD_CLOCK_CK2:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS2; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        case TAUD_CLOCK_CK3:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS3; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        /* Case of TAUD_CLOCK_CK0. */
        default:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TAUDnTPS_b.TAUDnPRS0; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }
    }

    /* Get the TAUD clock source. */
    uint32_t pclk_freq_hz = TAUD_CFG_CLOCK;

    if (TAUD_CLOCK_CK3 == p_extend->operation_clk)
    {
        clock_frequency = (uint32_t) ((pclk_freq_hz >> pclk_divisor) / (p_instance_ctrl->p_reg->TAUDnBRS + 1U)); /* PRQA S 0662, 1891, 4524 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1, DP_MSR_R-10.1_UC1 */
    }
    else
    {
        clock_frequency = (uint32_t) (pclk_freq_hz >> pclk_divisor);                                             /* PRQA S 4524 # DP_MSR_R-10.1_UC1 */
    }

    return clock_frequency;
}

/*******************************************************************************************************************//**
 * Update Channel Data register for master channel.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 **********************************************************************************************************************/
static void r_taud_update_cdr_master (taud_instance_ctrl_t * const p_instance_ctrl)            /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    switch (p_extend->taud_function)
    {
        case TAUD_FUNCTION_ONE_SHOT_PULSE_OUTPUT:
        {
            /* Set pulse delay count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_extend->
                                                                                                     delay_counts - 1U);
            break;
        }

        case TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT_DEADTIME:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts >>
                                                                                                      1U) - 1U);
            break;
        }

        case TAUD_FUNCTION_DELAY_PULSE_OUTPUT:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_INTERRUPT_REQUEST_SIGNAL_CULLING:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts >>
                                                                                                      1U) - 1U);
            break;
        }

        case TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts >>
                                                                                                      1U) - 1U);
            break;
        }

        case TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts >>
                                                                                                      1U) - 1U);
            break;
        }

        case TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts >>
                                                                                                      1U) - 1U);
            break;
        }

        /* Case of TAUD_FUNCTION_PWM_OUTPUT. */
        default:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_instance_ctrl->
                                                                                                     p_cfg->
                                                                                                     period_counts -
                                                                                                     1U);
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Update Channel Data register for independent channel operations.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 **********************************************************************************************************************/
static void r_taud_update_cdr_independent (taud_instance_ctrl_t * const p_instance_ctrl)       /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    switch (p_extend->taud_function)
    {
        case TAUD_FUNCTION_INPUT_INTERVAL_TIMER:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_ONE_PULSE_OUTPUT:
        {
            /* Set width counts. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) p_extend->
                                                                                         width_counts;
            break;
        }

        case TAUD_FUNCTION_CLOCK_DIVIDE:
        {
            /* Set divider value. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_extend->
                                                                                                      divider_value) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_EXTERNAL_EVENT_COUNT:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_DELAY_COUNT:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_1:
        {
            /* Set TAUDnCDRm value to 0xFFFF. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t)
                                                                                         TAUD_OVERFLOW_INTERRUPT_FUNCTION_CDR_VALUE;
            break;
        }

        case TAUD_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_2:
        {
            /* Set TAUDnCDRm value to 0xFFFF. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t)
                                                                                         TAUD_OVERFLOW_INTERRUPT_FUNCTION_CDR_VALUE;
            break;
        }

        case TAUD_FUNCTION_REAL_TIME_OUTPUT_TYPE_1:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_SIMULTANEOUS_REWRITE_TRIGGER_GENERATION_TYPE_1:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_INPUT_PULSE_INTERVAL_JUDGMENT:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        case TAUD_FUNCTION_INPUT_SIGNAL_WIDTH_JUDGMENT:
        {
            /* Set period count */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }

        /* Case of TAUD_FUNCTION_INTERVAL_TIMER. */
        default:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) ((p_instance_ctrl->
                                                                                                      p_cfg->
                                                                                                      period_counts) -
                                                                                                     1U);
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Update Channel Data register for slave channel.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 **********************************************************************************************************************/
static void r_taud_update_cdr_slave (taud_instance_ctrl_t * const p_instance_ctrl)             /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Calculate the CDRm value. */
    uint32_t cdr_value = (0U);

    if (TAUD_FUNCTION_PWM_OUTPUT == p_extend->taud_function)
    {
        /* Set duty cycle. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     duty_cycle_counts;
    }
    else if (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_1 == p_extend->taud_function)
    {
        /* Set duty cycle */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     duty_cycle_counts;
    }
    else if (TAUD_FUNCTION_ONE_SHOT_PULSE_OUTPUT == p_extend->taud_function)
    {
        /* Set pulse width counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) p_extend->width_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (TAUD_FUNCTION_DELAY_PULSE_OUTPUT == p_extend->taud_function)
    {
        if ((1U == p_extend->slave_ordinal_number) || (3U == p_extend->slave_ordinal_number))
        {
            /* Set pulse width counts for reference signal and delay signal. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) p_instance_ctrl->
                                                                                         p_cfg->duty_cycle_counts;
        }
        else if (2U == p_extend->slave_ordinal_number)
        {
            /* Set delay counts for delay signal. */
            p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                         (uint16_t) (p_extend->
                                                                                                     delay_counts - 1U);
        }
        else
        {
            /* Do nothing. */
        }
    }
    else if (TAUD_FUNCTION_INTERRUPT_REQUEST_SIGNAL_CULLING == p_extend->taud_function)
    {
        /* Set period count */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) ((p_instance_ctrl->p_cfg
                                                                                                  ->period_counts) -
                                                                                                 1U);
    }
    else if (TAUD_FUNCTION_TRIANGLE_PWM_OUTPUT == p_extend->taud_function)
    {
        /* Set CDRm value based on duty cycle counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) ((p_instance_ctrl->p_cfg
                                                                                                  ->period_counts -
                                                                                                  p_instance_ctrl->p_cfg
                                                                                                  ->duty_cycle_counts)
                                                                                                 >>
                                                                                                 1U);
    }
    else if (TAUD_FUNCTION_AD_CONVERSION_TRIGGER_TYPE_2 == p_extend->taud_function)
    {
        /* Set CDRm value based on duty cycle counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) ((p_instance_ctrl->p_cfg
                                                                                                  ->period_counts -
                                                                                                  p_instance_ctrl->p_cfg
                                                                                                  ->duty_cycle_counts)
                                                                                                 >>
                                                                                                 1U);
    }
    else if (TAUD_FUNCTION_TRIGGER_START_PWM_OUTPUT == p_extend->taud_function)
    {
        /* Set duty cycle. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     duty_cycle_counts;
    }
    else if (TAUD_FUNCTION_OFFSET_TRIGGER_OUTPUT == p_extend->taud_function)
    {
        /* Set pulse width counts */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) p_extend->width_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function) &&
             ((1U) == p_extend->slave_ordinal_number))
    {
        /* Set the number of interrupts of the Master Channel to be ignored
         * in each interrupt of Slave Channel 1 is generated. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     period_counts;
    }
    else if ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_2 == p_extend->taud_function) &&
             (((2U) == p_extend->slave_ordinal_number) || ((3U) == p_extend->slave_ordinal_number) ||
              ((4U) == p_extend->slave_ordinal_number) || ((5U) == p_extend->slave_ordinal_number) ||
              ((6U) == p_extend->slave_ordinal_number) || ((7U) == p_extend->slave_ordinal_number)))
    {
        if (0U == p_instance_ctrl->p_cfg->duty_cycle_counts)
        {
            cdr_value = p_instance_ctrl->p_cfg->period_counts >> 1U;
        }
        else if (p_instance_ctrl->p_cfg->duty_cycle_counts >= p_instance_ctrl->p_cfg->period_counts)
        {
            cdr_value = (0U);
        }
        else
        {
            cdr_value =
                (p_instance_ctrl->p_cfg->period_counts - p_instance_ctrl->p_cfg->duty_cycle_counts) >> 1U;
        }

        /* Set the CDRm value based on duty cycle counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 == p_extend->taud_function) &&
             ((1U) == p_extend->slave_ordinal_number))
    {
        /* Set the CDRm value 0x0000 for Slave Channel 1. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) (0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((TAUD_FUNCTION_NON_COMPLEMENTARY_MODULATION_OUTPUT_FUNCTION_TYPE_1 == p_extend->taud_function) &&
             (((2U) <= p_extend->slave_ordinal_number) && ((7U) >= p_extend->slave_ordinal_number)))
    {
        /* Set the CDRm value based on duty cycle counts for Slave Channel 2 to Slave Channel 7. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     duty_cycle_counts;
    }
    else if ((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) &&
             ((1U) == p_extend->slave_ordinal_number))
    {
        /* Set the number of interrupts of the Master Channel to be ignored
         * in each interrupt of Slave Channel 1 is generated. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint16_t) p_instance_ctrl->p_cfg->
                                                                                     period_counts;
    }
    else if ((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) &&
             (((2U) == p_extend->slave_ordinal_number) || ((4U) == p_extend->slave_ordinal_number) ||
              ((6U) == p_extend->slave_ordinal_number)))
    {
        if (0U == p_instance_ctrl->p_cfg->duty_cycle_counts)
        {
            cdr_value = p_instance_ctrl->p_cfg->period_counts >> 1U;
        }
        else if (p_instance_ctrl->p_cfg->duty_cycle_counts >= p_instance_ctrl->p_cfg->period_counts)
        {
            cdr_value = (0U);
        }
        else
        {
            cdr_value =
                (p_instance_ctrl->p_cfg->period_counts - p_instance_ctrl->p_cfg->duty_cycle_counts -
                 p_extend->deadtime_value) >> 1U;
        }

        /* Set the CDRm value based on duty cycle counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((TAUD_FUNCTION_COMPLEMENTARY_MODULATION_OUTPUT == p_extend->taud_function) &&
             (((3U) == p_extend->slave_ordinal_number) || ((5U) == p_extend->slave_ordinal_number) ||
              ((7U) == p_extend->slave_ordinal_number)))
    {
        if (1U > p_extend->deadtime_value)
        {
            cdr_value = (1U);
        }
        else
        {
            cdr_value = (p_extend->deadtime_value - 1U);
        }

        /* Set the dead time. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }
}

/*******************************************************************************************************************//**
 * Update Channel Data register for slave even channel.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 **********************************************************************************************************************/
static void r_taud_update_cdr_slave_even (taud_instance_ctrl_t * const p_instance_ctrl)        /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t * p_extend = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Calculate the CDRm value based on duty cycle counts. */
    uint32_t cdr_value = (0U);

    if (0U == p_instance_ctrl->p_cfg->duty_cycle_counts)
    {
        cdr_value = p_instance_ctrl->p_cfg->period_counts >> 1U;
    }
    else if (p_instance_ctrl->p_cfg->duty_cycle_counts >= p_instance_ctrl->p_cfg->period_counts)
    {
        cdr_value = (0U);
    }
    else
    {
        cdr_value =
            (p_instance_ctrl->p_cfg->period_counts - p_instance_ctrl->p_cfg->duty_cycle_counts -
             p_extend->deadtime_value) >> 1U;
    }

    if (p_extend->taud_function != TAUD_FUNCTION_ONE_PHASE_PWM_OUTPUT)
    {
        /* Set the CDRm value based on duty cycle counts. */
        p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Update Channel Data register for slave odd channel.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 **********************************************************************************************************************/
static void r_taud_update_cdr_slave_odd (taud_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    taud_extended_cfg_t const * p_extend =
        (taud_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t cdr_value = (0U);

    /* Prevent unsigned underflow when calculating deadtime_value - 1U. */
    if (2U > p_extend->deadtime_value)
    {
        cdr_value = 0U;
    }
    else
    {
        cdr_value = p_extend->deadtime_value - 1U;
    }

    /* Set the dead time. */
    p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = (uint16_t) cdr_value;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Gets the simultaneous rewrite state of the current channel.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 *
 * @retval     true                    Simultaneous rewrite is active.
 * @retval     false                   Simultaneous rewrite is not active.
 **********************************************************************************************************************/
static inline bool r_taud_rsf_active_get (taud_instance_ctrl_t * const p_instance_ctrl)                 /* PRQA S 3673 # Advisory R-8.13 */
{
    uint16_t channel_mask = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);                         /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */

    return 0U != (p_instance_ctrl->p_reg->TAUDnRSF & channel_mask);                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]  p_ctrl                  Instance control block.
 * @param[in]  event                   Event code
 * @param[in]  capture                 Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_taud_call_callback (taud_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    timer_callback_args_t args;

    args.event     = event;
    args.capture   = capture;
    args.p_context = p_ctrl->p_context;

    p_ctrl->p_callback(&args);
}

/*******************************************************************************************************************//**
 * Opens a TAUD channel.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 *
 * @retval     FSP_SUCCESS             Channel opened successfully.
 * @retval     FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval     FSP_ERR_ALREADY_OPEN    Channel is already open.
 **********************************************************************************************************************/
static fsp_err_t r_taud_channel_open (taud_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_cfg);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Initialize the control structure. */
    r_taud_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the TAUD. */
    r_taud_hardware_initialize(p_instance_ctrl);

    /* Set open flag. */
    p_instance_ctrl->open = TAUD_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes a TAUD channel and clears the associated hardware and driver state.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 *
 * @retval     FSP_SUCCESS             Channel closed successfully.
 * @retval     FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval     FSP_ERR_NOT_OPEN        Channel is not open.
 **********************************************************************************************************************/
static fsp_err_t r_taud_channel_close (taud_instance_ctrl_t * const p_instance_ctrl)
{
#if TAUD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    FSP_CRITICAL_SECTION_DEFINE;

    taud_extended_cfg_t * p_extend     = (taud_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint16_t const        channel_mask = (uint16_t) (1U << p_instance_ctrl->p_cfg->channel);       /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */

    /* Disable channel counter operation. */
    p_instance_ctrl->p_reg->TAUDnTT = channel_mask;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TAUDn Channel Mode OS Register. */
    p_instance_ctrl->p_reg->TAUDnCMOR[p_instance_ctrl->p_cfg->channel].TAUDnCMOR = 0U;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TAUDn Channel Mode User Register. */
    p_instance_ctrl->p_reg->TAUDnCMUR[p_instance_ctrl->p_cfg->channel].TAUDnCMUR = 0U;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TAUDn Channel Data Register. */
    p_instance_ctrl->p_reg->TAUDnCDR[p_instance_ctrl->p_cfg->channel].TAUDnCDR = 0U;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Output Mode settings. */
    if (TAUD_OUTPUT_ENABLE == p_extend->output_enable)
    {
        FSP_CRITICAL_SECTION_ENTER;

        p_instance_ctrl->p_reg->TAUDnTOE &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTO  &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTOM &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTOC &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTOL &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTDE &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTDM &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTDL &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTRE &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTRO &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnTME &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Clear TAUDn Channel Real-time Output Control Register. */
    p_instance_ctrl->p_reg->TAUDnTRC &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Simultaneous Rewrite registers. */
    if (TAUD_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        FSP_CRITICAL_SECTION_ENTER;

        p_instance_ctrl->p_reg->TAUDnRDE &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnRDS &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnRDM &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TAUDnRDC &= (uint16_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Clear open flag. */
    p_instance_ctrl->open = TAUD_CLEAR;

    /* Clear the slave channel bit mask. */
    p_instance_ctrl->slave_channels_mask = 0U;
    p_instance_ctrl->output_mask         = 0U;
    p_instance_ctrl->channels_mask       = 0U;
    p_instance_ctrl->master_channel_mask = 0U;

    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void taud_int_isr (taud_instance_ctrl_t *p_instance_ctrl)
{
    uint32_t capture         = (0U);

    timer_event_t event = TIMER_EVENT_CYCLE_END;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_taud_call_callback(p_instance_ctrl, event, capture);
    }
}
