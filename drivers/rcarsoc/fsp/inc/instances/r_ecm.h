/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ECM_H
#define R_ECM_H

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/
#include "r_ecm_api.h"
#include "r_ecm_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/******************************************************************************************************************//**
 * @addtogroup ECM
 * @{
 *********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/
#define ECM_ERR_INST(inst, val)    (((inst) <= BSP_FEATURE_ECM_INSTANCE) ? (val) : 0UL) /* PRQA S 1534 # Advisory R-2.5 */

/**********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

/** Struct to collect error source and interrupt type when interrupt occur */
typedef struct st_ecm_err_src_int_type /* PRQA S 1536 # Advisory R-2.4 */
{
    ecm_error_source_t   err_src;      ///< ECM error factor
    ecm_interrupt_type_t int_type;     ///< ECM interrupt type
} ecm_err_src_int_type_t;

/* Reactions of an error source, the values can be combined */
typedef enum e_ecm_err_action
{
    ECM_ERR_ACTION_NONE      = 0x00U,  /* No reaction */
    ECM_ERR_ACTION_INTERRUPT = 0x01U,  /* Interrupt notification (ECMERRINCR) */
    ECM_ERR_ACTION_RESET     = 0x02U,  /* Internal reset (ECMERRRSTR) */
} ecm_err_action_t;


/** Control block used by driver. DO NOT INITIALIZE */
typedef struct st_ecm_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t     open;                                 ///< Driver ID.
    ecm_ctrl_t * p_ctrl;                               ///< Pointer to control block.

    /* Pointer to base register. */
    R_ECM0_Type  * p_reg_ecm0;                         ///< Pointer to ECM Common unit register base address.

    ecm_cfg_t const * p_cfg;                           ///< Pointer to ECM configuration parameters.
    void (* p_callback)(ecm_callback_args_t * p_args); ///< Pointer to callback.
    ecm_callback_args_t * p_callback_memory;           ///< Pointer to optional callback argument memory.
    void const          * p_context;                   ///< Pointer to context to be passed into callback function.
} ecm_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 *********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const ecm_api_t g_ecm_on_ecm;

/** @endcond */

/**********************************************************************************************************************
 * Public APIs
 *********************************************************************************************************************/
fsp_err_t R_ECM_Open(ecm_ctrl_t const * p_api_ctrl, ecm_cfg_t const * const p_cfg);
fsp_err_t R_ECM_Close(ecm_ctrl_t const * p_api_ctrl);
fsp_err_t R_ECM_ErrorOutClear(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source);
fsp_err_t R_ECM_PseudoErrorGenerate(ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source);
fsp_err_t R_ECM_CallbackSet(ecm_ctrl_t const          * p_api_ctrl,
                            void (                    * p_callback)(ecm_callback_args_t * p_args),
                            void const * const          p_context,
                            ecm_callback_args_t * const p_callback_memory);
fsp_err_t R_ECM_InternalResetCheck(ecm_event_t * event);
fsp_err_t R_ECM_LoopbackExecute(ecm_ctrl_t const * p_api_ctrl);
fsp_err_t R_ECM_DelayTimerStart(ecm_ctrl_t const * p_api_ctrl);
fsp_err_t R_ECM_DelayTimerStop(ecm_ctrl_t const * p_api_ctrl);
fsp_err_t R_ECM_ErrorStatusRead(ecm_ctrl_t const  * p_api_ctrl,
                                ecm_error_source_t  err_source,
                                ecm_error_state_t * p_err_state);

/******************************************************************************************************************//**
 * @} (end defgroup ECM)
 *********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
