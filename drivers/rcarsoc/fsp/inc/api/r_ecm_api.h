/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ECM_API_H_
#define R_ECM_API_H_

/******************************************************************************************************************//**
 * @ingroup RENESAS_MONITORING_INTERFACES
 * @defgroup ECM_API ECM Interface
 * @brief Interface for Error Control Module functions.
 *
 * @section ECM_API_SUMMARY Summary
 * ECM (Error Control Module) collects error signals coming from different error sources and monitoring
 * circuits.
 *
 * The error control interface can be implemented by:
 * @ref ECM
 *
 * @{
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/
#define ECM_INSTANCE_MAX         (64U)
#define ECM_ERROROUT_PIN_NONE    ((ecm_errorout_pin_t) 0xFFFFU) ///< ERROROUT signal is not configured to any pins

/**********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

/** Events that can trigger a callback function. */
typedef enum e_ecm_event
{
    ECM_EVENT_NONE           = 0,          ///< No ECM event occurs
    ECM_EVENT_INT_2          = 0x01U << 0, ///< ECM maskable interrupt 2.
    ECM_EVENT_INT_1          = 0x01U << 1, ///< ECM maskable interrupt 1.
    ECM_EVENT_INTERNAL_RESET = 0x01U << 2  ///< ECM internal reset event.
} ecm_event_t;

/** Clear Invalidation Function. */
typedef enum e_ecm_clear_invalidation
{
    ECM_CLEAR_INVALIDATION_DISABLE = 0x00, ///< Disable error output clear invalidation function.
    ECM_CLEAR_INVALIDATION_ENABLE  = 0x01, ///< Enable error output clear invalidation function.
} ecm_clear_invalidation_t;

/** Select the generation type of INTECMMI or INTECMNMI level interrupt */
typedef enum e_ecm_interrupt_type
{
    ECM_INTERRUPT_TYPE_2 = 0,          ///< Select maskable interrupt 2.
    ECM_INTERRUPT_TYPE_1 = 1,          ///< Select maskable interrupt 1.
} ecm_interrupt_type_t;

/** Error source state */
typedef enum e_ecm_error_state
{
    ECM_ERROR_STATE_NOT_OCCURRED     = 0, ///< Error not occurred.
    ECM_ERROR_STATE_OCCURRED         = 1, ///< Error occurred at master and checker.
    ECM_ERROR_STATE_CHECKER_OCCURRED = 2, ///< Error checker occurred.
    ECM_ERROR_STATE_MASTER_OCCURRED  = 3, ///< Error master occurred.
} ecm_error_state_t;

/** Error Pulse Configuration */
typedef enum e_ecm_pulse_config
{
    ECM_PULSE_CONFIG_NON_DYNAMIC = 0,            ///< Error output pin is not dynamic.
    ECM_PULSE_CONFIG_DYNAMIC     = 1,            ///< Error output pin is dynamic mode.
} ecm_pulse_config_t;

typedef bsp_io_port_pin_t ecm_errorout_pin_t;    ///< Predefined ERROROUT pin options.
typedef uint32_t          ecm_mask_int_type_t;   ///< Predefined mask interrupt type.
typedef uint32_t          ecm_mask_int_notify_t; ///< Predefined mask interrupt notification.
typedef uint32_t          ecm_internal_reset_t;  ///< Predefined internal reset.
typedef uint32_t          ecm_error_mask_t;      ///< Predefined error mask.
typedef uint32_t          ecm_delay_timer_t;     ///< Predefined delay timer.
typedef uint32_t          ecm_error_trigger_t;   ///< Predefined error trigger n mask.

/** Callback function parameter data. */
typedef struct st_ecm_callback_args
{
    ecm_event_t  interrupt_event;      ///< The type of maskable interrupt that trigger interrupt callback.
    uint32_t     error_source;         ///< Error source that trigger interrupt callback.
    void const * p_context;            ///< Placeholder for user data. Set in @ref ecm_api_t::open.
} ecm_callback_args_t;

/** Driver configuration set in @ref ecm_api_t::open. All elements except p_extend are required and must be
 *  initialized. */
typedef struct st_ecm_cfg
{
    uint8_t   ipl1;                                         ///< ECM maskable interrupt priority.
    IRQn_Type int1_irq;                                     ///< ECM maskable interrupt.

    uint8_t   ipl2;                                         ///< ECM maskable interrupt priority.
    IRQn_Type int2_irq;                                     ///< ECM maskable interrupt.

    ecm_mask_int_type_t   int_type[ECM_INSTANCE_MAX];       ///< Select FE/EI level maskable interrupts.
    ecm_mask_int_notify_t int_notify[ECM_INSTANCE_MAX];     ///< Generate an interrupt if enabled.
    ecm_internal_reset_t  internal_reset[ECM_INSTANCE_MAX]; ///< Generate an internal reset if enabled.

    /**
     * Maskable interrupt will be raised after delay timer overflow occur.
     */
    ecm_delay_timer_t delay_timer_cfg[ECM_INSTANCE_MAX];

    /**
     * Select whether this error will be masked at output.
     *
     */
    ecm_error_mask_t err_mask[ECM_INSTANCE_MAX];

    /**
     * Select whether this error will be triggered n masked at output.
     *
     */
    ecm_error_trigger_t err_trigger[ECM_INSTANCE_MAX];
    uint32_t            delay_timer_compare_value; ///< Value to compare to delay timer counter.

    /**
     * Specify clock cycles valid to clear error output requested by software.
     */
    uint32_t clear_invalidation_clk_cycles;

    ecm_pulse_config_t dynamic_mode;   ///< Cause ERROROUT pin to pulse while free error.

    /**
     * Select whether to use Error Clear Invalidation function.
     */
    ecm_clear_invalidation_t clear_invalidation;

    /**
     * Select pin for ERROROUT signal.
     */
    ecm_errorout_pin_t errorout_pin;

    uint8_t error_trigger_sig;         ///< Select error trigger signal

    uint8_t enable_feint;              ///< Select to enable FEINT

    /**
     * Pointer to callback that is called when an isr happen.
     */
    void (* p_callback)(ecm_callback_args_t * cb_data);
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
    void const * p_context;            ///< Placeholder for user data.
} ecm_cfg_t;

/** ECM control block.  Allocate an instance specific control block to pass into the ECM API calls.
 * @par Implemented as
 * - ECM_instance_ctrl_t
 */
typedef void ecm_ctrl_t;

/** ECM functions implemented at the HAL layer will follow this API. */
typedef struct st_ecm_api
{
    /**
     * Initial configuration ECM Unit.
     *
     * @param[in,out] p_api_ctrl Pointer to control block.
     * @param[in] p_cfg      Pointer to configuration structure.
     */
    fsp_err_t (* open)(ecm_ctrl_t const * p_api_ctrl, ecm_cfg_t const * const p_cfg);

    /** Close ECM module, disable maskable interrupt.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     */

    fsp_err_t (* close)(ecm_ctrl_t const * p_api_ctrl);

    /**
     * Clear Error at output.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     * @param[in] err_source Error source to clear.
     */
    fsp_err_t (* errorOutClear)(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source);

    /**
     * Generate an error is identical to a real error source.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     * @param[in] err_source Error source to generate a pseudo error.
     */

    fsp_err_t (* pseudoErrorGenerate)(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source);

    /**
     * Mask the individual error sources of the error pin output.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     * @param[in] err_source Error source to read status.
     * @param[out] p_err_state Pointer to error source state where status can be allocated.
     */

    fsp_err_t (* errorStatusRead)(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source,
                                  ecm_error_state_t * p_err_state);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_api_ctrl               Control block set in @ref ecm_api_t::open call.
     * @param[in]   p_callback               Callback function to register.
     * @param[in]   p_context                Pointer to send to callback function.
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */

    fsp_err_t (* callbackSet)(ecm_ctrl_t const * p_api_ctrl, void (* p_callback)(ecm_callback_args_t *),
                              void const * const p_context, ecm_callback_args_t * const p_callback_memory);

    /**
     * ECM Loopback Test using PPR register.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     */

    fsp_err_t (* loopbackExecute)(ecm_ctrl_t const * p_api_ctrl);

    /**
     * ECM Start Delay Timeout function.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     */

    fsp_err_t (* delayTimerStart)(ecm_ctrl_t const * p_api_ctrl);

    /**
     * ECM Stop Delay Timeout function.
     *
     * @param[in] p_api_ctrl Pointer to control block.
     */

    fsp_err_t (* delayTimerStop)(ecm_ctrl_t const * p_api_ctrl);
} ecm_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_ecm_instance
{
    ecm_ctrl_t      * p_ctrl;          ///< Pointer to the control structure for this instance
    ecm_cfg_t const * p_cfg;           ///< Pointer to the configuration structure for this instance
    ecm_api_t const * p_api;           ///< Pointer to the API structure for this instance
} ecm_instance_t;

/** @} (end defgroup ECM_API) */
/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ECM_API_H_ */
