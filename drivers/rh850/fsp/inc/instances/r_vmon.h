/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_VMON_H
#define R_VMON_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_vmon_api.h"
#include "r_vmon_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup VMON
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** VMON diag mode */
typedef enum e_vmon_diag_mode              /* PRQA S 1536 # Advisory R-2.4 */
{
    VMON_DIAG_MODE_LOW  = 1,               ///< Diagnostics low voltage
    VMON_DIAG_MODE_HIGH = 2,               ///< Diagnostics high voltage
    VMON_DIAG_MODE_BOTH = 3,               ///< Diagnostics both high/low voltage
} vmon_diag_mode_t;

/** VMON diag vmonout function */
typedef enum e_vmon_diag_vmonout           /* PRQA S 1536 # Advisory R-2.4 */
{
    VMON_DIAG_VMONOUT_DISABLE = 0,         ///< Disable diagnostics vmonout function
    VMON_DIAG_VMONOUT_ENABLE  = 1,         ///< Enable diagnostics vmonout function
} vmon_diag_vmonout_t;

/** VMON reset mode */
typedef enum e_vmon_reset_mode             /* PRQA S 1536 # Advisory R-2.4 */
{
    VMON_RESET_MODE_HIGH = 5,              ///< Reset by high voltage
    VMON_RESET_MODE_LOW  = 6,              ///< Reset by low voltage
    VMON_RESET_MODE_BOTH = 7,              ///< Reset by both high/low voltage
} vmon_reset_mode_t;

/** VMON FBIST mask */
typedef enum e_vmon_fbist                  /* PRQA S 1536 # Advisory R-2.4 */
{
    VMON_FBIST_MASK     = 0,               ///< ErrorOut/RequestReset can be masked
    VMON_FBIST_NOT_MASK = 1                ///< ErrorOut/RequestReset cannot be masked
} vmon_fbist_t;

/** VMON Extended Configuration */
typedef struct st_vmon_extended_cfg        /* PRQA S 1536 # Advisory R-2.4 */
{
    vmon_diag_vmonout_t diag_vmonout;      ///< Disable/Enable diagnostics VMONOUT function
    vmon_diag_mode_t    diag_e0vcc_mode;   ///< Select diagnostics E0VCC mode
    vmon_diag_mode_t    diag_vcc_mode;     ///< Select diagnostics VCC mode
    vmon_diag_mode_t    diag_isovdd_mode;  ///< Select diagnostics E0VCC mode
    vmon_diag_mode_t    diag_awovdd_mode;  ///< Select diagnostics AWOVDD mode
    vmon_diag_mode_t    diag_vdd2_mode;    ///< Select diagnostics VDD2 mode
    vmon_reset_mode_t   reset_e0vcc_mode;  ///< Select reset E0VCC mode
    vmon_reset_mode_t   reset_vcc_mode;    ///< Select reset VCC mode
    vmon_reset_mode_t   reset_isovdd_mode; ///< Select reset isovdd mode
    vmon_reset_mode_t   reset_vdd2_mode;   ///< Select reset VDD2 mode
    vmon_fbist_t        fbist_isovdd_mask; ///< Select fbist isovdd mask mode
    vmon_fbist_t        fbist_vdd2_mask;   ///< Select fbist vdd2 mask mode
    vmon_fbist_t        fbist_awovdd_mask; ///< Select fbist vdd2 mask mode
} vmon_extended_cfg_t;

typedef struct st_vmon_instance_ctrl       /* PRQA S 1536 # Advisory R-2.4 */
{
    vmon_cfg_t const   * p_cfg;            ///< Pointer to VMON configuration structure
    R_SYS0_A_VMON_Type * p_vmon_reg;       ///< Pointer to VMON register structure
    uint32_t             open;             ///< Flag indicating if the VMON instance is opened
} vmon_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const vmon_api_t g_vmon_on_vmon; ///< VMON API structure instance for the VMON driver

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_VMON_Open(vmon_ctrl_t * const p_ctrl, vmon_cfg_t const * const p_cfg);
fsp_err_t R_VMON_FactorDetection(vmon_ctrl_t * const p_ctrl, vmon_factor_status_t * p_status);
fsp_err_t R_VMON_Diagnosis(vmon_ctrl_t * const p_ctrl, vmon_diag_reset_t reset);
fsp_err_t R_VMON_Close(vmon_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup VMON)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif                                 /* R_VMON_H */
