/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_VMON_API_H
#define R_VMON_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MONITORING_INTERFACES
 * @defgroup VMON_API VMON Interface
 * @brief Interface for Voltage Monitor functions.
 *
 * @section VMON_API_Summary Summary
 * The VMON interface for the Voltage Monitor (VMON) peripheral provides APIs to configure, control, and monitor
 * voltage detection functions.
 *
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** VMON diagnosis reset enable. */
typedef enum e_vmon_diag_reset
{
    VMON_DIAG_RESET_DISABLE,           ///< Diagnosis reset disable
    VMON_DIAG_RESET_ENABLE,            ///< Diagnosis reset enable
} vmon_diag_reset_t;

#ifndef BSP_OVERRIDE_VMON_FACTOR_DETECTION_T

/**Factor detection status. */
typedef enum e_vmon_factor_detection
{
    VMON_FACTOR_DETECTION_NO_VIOLATION,   ///< No high voltage violation detected
    VMON_FACTOR_DETECTION_LOW_VIOLATION,  ///< Low voltage violation detected
    VMON_FACTOR_DETECTION_HIGH_VIOLATION, ///< High voltage violation detected
} vmon_factor_detection_t;

#endif

#ifndef BSP_OVERRIDE_VMON_FACTOR_STATUS_T

/** VMON factor status structure. */
typedef struct st_vmon_factor_status
{
    vmon_factor_detection_t isovdd_status; ///< High/Low voltage isovdd status
    vmon_factor_detection_t e0vcc_status;  ///< High/Low voltage e0vcc status
} vmon_factor_status_t;

#endif

/** VMON configuration structure. */
typedef struct st_vmon_cfg
{
    void const * p_extend;             ///< Extension parameter for hardware-specific settings
} vmon_cfg_t;

/** VMON control block.  Allocate an instance specific control block to pass into the VMON API calls.
 */
typedef void vmon_ctrl_t;              ///< Control structure placeholder for VMON instance

/** VMON API structure. */
typedef struct st_vmon_api
{
    /** Initial configuration.
     *
     * @param[in]  p_ctrl       Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]  p_cfg        Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(vmon_ctrl_t * const p_ctrl, vmon_cfg_t const * const p_cfg);

    /** Detects voltage factor thresholds.
     *
     * @param[in]   p_ctrl     Control block set in @ref vmon_api_t::open call for this channel.
     * @param[out]  p_status   Pointer to status structure to be updated with the current voltage factor status.
     */
    fsp_err_t (* factorDetect)(vmon_ctrl_t * const p_ctrl, vmon_factor_status_t * p_status);

    /** Performs VMON diagnostic checks.
     *
     * @param[in]  p_ctrl     Control block set in @ref vmon_api_t::open call for this channel.
     * @param[in]  reset      Enable/Disable reset during diagnostic.
     */
    fsp_err_t (* diagnose)(vmon_ctrl_t * const p_ctrl, vmon_diag_reset_t reset);

    /** Closes and deinitializes the VMON module.
     *
     * @param[in]  p_ctrl       Pointer to control block. Must be declared by user. Elements set here.
     */
    fsp_err_t (* close)(vmon_ctrl_t * const p_ctr);
} vmon_api_t;

/** VMON instance structure. */
typedef struct st_vmon_instance
{
    vmon_ctrl_t      * p_ctrl;         ///< Pointer to control structure
    vmon_cfg_t const * p_cfg;          ///< Pointer to configuration structure
    vmon_api_t const * p_api;          ///< Pointer to API structure
} vmon_instance_t;

/** @} (end defgroup VMON_API) */
/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif                                 /* R_VMON_API_H */
