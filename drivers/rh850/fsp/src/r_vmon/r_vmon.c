/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "r_vmon.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* ASCII value "VMON" (0x564D4F4EU) used to check if the channel is open */
#define VMON_OPEN                        (0x564D4F4EU)

#define VMON_OUTFC_ENABLE_BIT            (0x01U)
#define VMON_OUTF_ENABLE_BIT             (0x01U)

/* Clear/reset configurations */
#define VMON_CLEAR                       (0x00U)

/* Diagnostic mode configurations */
#define VMON_DIAGMEW_ENABLE              (0x01U)

/* Key codes for enabling/disabling VMON */
#define VMON_KEY_CODE_ENABLE             (0xA5A5A501U)
#define VMON_KEY_CODE_DISABLE            (0xA5A5A500U)

/* Protection and retry configurations */
#define VMONDIAG_CLEARRETRY_MAX          (0xFFFFU)

/* Time to switch of the detection level */
#define VMON_DIAGNOSIS_DETECTION_TIME    (700)

#define VMON_GET_STATUS(reg, bit)    (((reg) >> (bit)) & 0x3u) /* PRQA S 3472 # Advisory D-4.9 */

/***********************************************************************************************************************
 * Private constants
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t r_vmon_clear_flags(vmon_instance_ctrl_t const * p_ctrl, uint32_t clear_retry_count);
static fsp_err_t r_vmon_check_diagnostic_results(vmon_instance_ctrl_t const * p_ctrl,
                                                 vmon_extended_cfg_t const  * p_extend);
static void r_vmon_set_reset(vmon_instance_ctrl_t const * p_ctrl, vmon_extended_cfg_t const * p_extend);

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

const vmon_api_t g_vmon_on_vmon =           /* PRQA S 1502 # Advisory R-2.8 */
{
    .open         = R_VMON_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .close        = R_VMON_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .factorDetect = R_VMON_FactorDetection, /* PRQA S 3635 # Advisory R-17.12 */
    .diagnose     = R_VMON_Diagnosis,       /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup VMON
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * This function configures the VMON registers and sets up the necessary hardware configuration for operation.
 * Implements @ref vmon_api_t::open
 * It must be called before any other API interacting with the VMON.
 * @retval FSP_SUCCESS                     VMON instance is initialize successfully
 * @retval FSP_ERR_ASSERTION               The pointer input is NULL
 * @retval FSP_ERR_ALREADY_OPEN            VMON instance has already opened
 **********************************************************************************************************************/
fsp_err_t R_VMON_Open (vmon_ctrl_t * const p_ctrl, vmon_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    /* Cast the control structure to an instance-specific control structure. */
    vmon_instance_ctrl_t * p_instance_ctrl = (vmon_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

    /* Perform parameter checking if enabled. */
#if VMON_CFG_PARAM_CHECKING_ENABLE

    /* Assert that the control structure pointer is not NULL. */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    /* Ensure the monitor instance is not already open, otherwise, return an error. */
    FSP_ERROR_RETURN(VMON_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Retrieve extended configuration from the control structure. */
    vmon_extended_cfg_t const * p_extend = (vmon_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Store the configuration pointer in the control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set the VMON register address in the control structure. */
    p_instance_ctrl->p_vmon_reg = R_SYS0_A_VMON;                    /* PRQA S 0306 # Advisory R-11.4 */

    /* Enable VMON register access by setting the protection key. */
    p_instance_ctrl->p_vmon_reg->VMONKCPROT = VMON_KEY_CODE_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_vmon_set_reset(p_instance_ctrl, p_extend);

    /* Disable VMON register access by clearing the protection key. */
    p_instance_ctrl->p_vmon_reg->VMONKCPROT = VMON_KEY_CODE_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Mark the monitor instance as open. */
    p_instance_ctrl->open = VMON_OPEN;

    /* Return success status. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * This function checks for high and low voltage violations, updates the status accordingly, and clears any detected
 * violation flags. It returns a success or error status based on the detection results.
 * Implements @ref vmon_api_t::factorDetect
 *
 * @retval FSP_SUCCESS                     VMON factor detection executed successfully
 * @retval FSP_ERR_ASSERTION               Invalid pointer input detected
 * @retval FSP_ERR_NOT_OPEN                VMON module is not active
 **********************************************************************************************************************/
fsp_err_t R_VMON_FactorDetection (vmon_ctrl_t * const p_ctrl, vmon_factor_status_t * p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    /* Cast the control structure to an instance-specific control structure. */
    vmon_instance_ctrl_t const * p_instance_ctrl = (vmon_instance_ctrl_t const *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize return value to indicate success by default. */
    fsp_err_t return_val = FSP_SUCCESS;

    /* Perform parameter checking if enabled. */
#if VMON_CFG_PARAM_CHECKING_ENABLE

    /* Validate control structure pointer. */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);

    /* Ensure the monitor instance is not already open. */
    FSP_ERROR_RETURN(VMON_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type * p_reg = (R_SYS0_A_VMON_Type *) p_instance_ctrl->p_vmon_reg;

    p_reg->VMONKCPROT = VMON_KEY_CODE_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_VMON_AWOVDD_AVAILABLE)

    /* AWOVDD voltage detection result */
    p_status->awovdd_status =
        (vmon_factor_detection_t) VMON_GET_STATUS(p_reg->VMONF, R_SYS0_A_VMON_VMONF_AWOVDDLVF_Pos); /* PRQA S 0662, 4342, 3469, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.9, DP_MSR_R-10.8_UC1 */
#elif (1U == BSP_FEATURE_VMON_VDD2_AVAILABLE)

    /* VDD2 voltage detection result */
    p_status->vdd2_status =
        (vmon_factor_detection_t) VMON_GET_STATUS(p_reg->VMONF, R_SYS0_A_VMON_VMONF_VDD2LVF_Pos); /* PRQA S 0662, 4342, 3469, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.9, DP_MSR_R-10.8_UC1 */
#endif

    /* ISOVDD voltage detection result */
    p_status->isovdd_status =
        (vmon_factor_detection_t) VMON_GET_STATUS(p_reg->VMONF, R_SYS0_A_VMON_VMONF_ISOVDDLVF_Pos); /* PRQA S 0662, 4342, 3469, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.9, DP_MSR_R-10.8_UC1 */

    /* VCC voltage detection result */
    p_status->vcc_status =
        (vmon_factor_detection_t) VMON_GET_STATUS(p_reg->VMONF, R_SYS0_A_VMON_VMONF_VCCLVF_Pos);    /* PRQA S 0662, 4342, 3469, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.9, DP_MSR_R-10.8_UC1 */

    /* E0VCC voltage detection result */
    p_status->e0vcc_status =
        (vmon_factor_detection_t) VMON_GET_STATUS(p_reg->VMONF, R_SYS0_A_VMON_VMONF_E0VCCLVF_Pos);  /* PRQA S 0662, 4342, 3469, 4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.9, DP_MSR_R-10.8_UC1 */

    /* Set the VMONFC register to clear all status flags. */
    p_reg->VMONFC = BSP_FEATURE_VMON_FC_ENABLE;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable VMON register access by clearing the protection key. */
    p_reg->VMONKCPROT = VMON_KEY_CODE_DISABLE;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Return the function's success or failure status. */
    return return_val;
}

/*******************************************************************************************************************//**
 * This function enables diagnostic mode, checks for voltage violations, and clears diagnostic flags.
 * It validates the input, ensures the monitor is not already in use, and handles diagnostic status updates.
 * Implements @ref vmon_api_t::diagnose
 *
 * @retval FSP_SUCCESS                             Diagnosis completed successfully
 * @retval FSP_ERR_ASSERTION                       Invalid pointer input detected
 * @retval FSP_ERR_NOT_OPEN                        VMON module is not active
 * @retval FSP_ERR_VMON_DIAGNOSTIC_RESET_FAIL      VMON diagnostic reset behavior is incorrect
 * @retval FSP_ERR_VMON_DIAGNOSTIC_VMONOUT_FAIL    VMON diagnostic vmonout behavior is incorrect
 * @retval FSP_ERR_VMON_DIAGNOSTIC_FAIL            VMON diagnostic result does not match the expected value
 * @retval FSP_ERR_VMON_DIAGNOSTIC_CLEAR_FLAG_FAIL Failed to clear VMONF and VMONOUTF flags during VMON diagnostic.
 **********************************************************************************************************************/
fsp_err_t R_VMON_Diagnosis (vmon_ctrl_t * const p_ctrl, vmon_diag_reset_t reset)          /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    /* Cast the control structure to an instance-specific control structure. */
    vmon_instance_ctrl_t const * p_instance_ctrl = (vmon_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize return value to indicate success by default. */
    fsp_err_t return_val = FSP_SUCCESS;

    /* Perform parameter checking if enabled. */
#if VMON_CFG_PARAM_CHECKING_ENABLE

    /* Validate control structure pointer. */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);

    /* Ensure the monitor instance is not already open. */
    FSP_ERROR_RETURN(VMON_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Retrieve extended configuration from the control structure. */
    vmon_extended_cfg_t const * p_extend = (vmon_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Retrieve the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type * p_reg = p_instance_ctrl->p_vmon_reg;

    /* Initialize a counter for retry attempts during flag clearing. */
    uint32_t clear_retry_count = VMONDIAG_CLEARRETRY_MAX;

    /* Enable VMON register access by setting the protection key. */
    p_reg->VMONKCPROT = VMON_KEY_CODE_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if diagnostic results are available; if not, perform the reset procedure. */
    if (FSP_SUCCESS != r_vmon_check_diagnostic_results(p_instance_ctrl, p_extend))
    {
        /* Clear any diagnostic flags, retrying if necessary. */
        return_val = r_vmon_clear_flags(p_instance_ctrl, clear_retry_count);
        FSP_ERROR_RETURN(FSP_SUCCESS == return_val, return_val);

        /* Clear Power On Reset Flag */
        R_BSP_McuResetClearFlags();

        /* Enable diagnostic mode for voltage monitoring by setting the appropriate mask bit. */
        p_reg->VMONDMASK |= BSP_FEATURE_VMON_DMASK_ENABLE;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (VMON_DIAG_RESET_ENABLE == reset)
        {
            p_reg->VMONDMASK &= BSP_FEATURE_VMON_RESET_DMASK_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (VMON_DIAG_VMONOUT_ENABLE == p_extend->diag_vmonout)
        {
            p_reg->VMONDMASK &= BSP_FEATURE_VMON_OUT_DMASK_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Configures the diagnostic mode for the VMON and performs the diagnostic check based on
         * the selected mode. *
         */
#if (1U == BSP_FEATURE_VMON_AWOVDD_AVAILABLE)
        p_reg->VMONDIAG =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          (uint8_t) (((uint8_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos) |
                                     (uint8_t) p_extend->diag_awovdd_mode);
#elif (1U == BSP_FEATURE_VMON_VDD2_AVAILABLE)
        p_reg->VMONDIAG =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          (uint8_t) (((uint8_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos) |
                                     (uint8_t) p_extend->diag_vdd2_mode);
#else
        p_reg->VMONDIAG =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          (uint8_t) (((uint8_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                     ((uint8_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos));
#endif

        /* Wait for stabilization of the diagnostic results. */
        R_BSP_SoftwareDelay(VMON_DIAGNOSIS_DETECTION_TIME, BSP_DELAY_UNITS_MICROSECONDS);
    }

    /* Check the reset flags and diagnostic status. */
    if ((VMON_DIAG_RESET_ENABLE == reset) && (BSP_RESET_VMON != R_BSP_McuResetGetFlags())) /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
    {
        /* If reset flag does not indicate a VMON reset, set the status as wakeup from another source. */
        return_val = FSP_ERR_VMON_DIAGNOSTIC_RESET_FAIL;
        FSP_ERROR_RETURN(FSP_SUCCESS == return_val, return_val);
    }

    /* Check diagnostic results, if failure, update status and return failure. */
    return_val = r_vmon_check_diagnostic_results(p_instance_ctrl, p_extend);
    FSP_ERROR_RETURN(FSP_SUCCESS == return_val, return_val);

    /* Clear diagnostic flags. */
    p_reg->VMONDIAG = VMON_CLEAR;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for stabilization of the diagnostic results. */
    R_BSP_SoftwareDelay(VMON_DIAGNOSIS_DETECTION_TIME, BSP_DELAY_UNITS_MICROSECONDS);

    /* Retry flag clearing if necessary. */
    return_val = r_vmon_clear_flags(p_instance_ctrl, clear_retry_count);
    FSP_ERROR_RETURN(FSP_SUCCESS == return_val, return_val);

    /* Disable diagnostic mode by clearing the mask bit. */
    p_reg->VMONDMASK = VMON_CLEAR;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the VMON diagnostic end of wait flag. */
    p_reg->VMONDIAGMEW = VMON_DIAGMEW_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable VMON register access by clearing the protection key. */
    p_reg->VMONKCPROT = VMON_KEY_CODE_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Return the function's success or failure status. */
    return return_val;
}

/*******************************************************************************************************************//**
 * Closes the VMON module and marks it as inactive. If parameter checking is enabled, the function validates input
 * parameters. Implements @ref vmon_api_t::close
 *
 * @retval FSP_SUCCESS                      Module closed successfully.
 * @retval FSP_ERR_ASSERTION                The control block pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 VMON module is not active
 **********************************************************************************************************************/
fsp_err_t R_VMON_Close (vmon_ctrl_t * const p_ctrl)                           /* PRQA S 1505 # Advisory R-8.7 */
{
    /* Cast the control structure to an instance-specific control structure. */
    vmon_instance_ctrl_t * p_instance_ctrl = (vmon_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize return value to indicate success by default. */
    fsp_err_t return_val = FSP_SUCCESS;

#if VMON_CFG_PARAM_CHECKING_ENABLE

    /* Assert that the control structure pointer is not NULL. */
    FSP_ASSERT(NULL != p_instance_ctrl);

    /* Ensure the monitor instance is not already open, otherwise, return an error. */
    FSP_ERROR_RETURN(VMON_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Retrieve the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type * p_reg = p_instance_ctrl->p_vmon_reg;

    /* Enable VMON register access by setting the protection key. */
    p_reg->VMONKCPROT = VMON_KEY_CODE_ENABLE;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear diagnostic flags. */
    p_reg->VMONDIAG = VMON_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the VMONFC register to clear all status flags. */
    p_reg->VMONFC = BSP_FEATURE_VMON_FC_ENABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the VMONOUTFC register to enable flag clearing. */
    p_reg->VMONOUTFC = VMON_OUTFC_ENABLE_BIT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable VMON register access by clearing the protection key. */
    p_reg->VMONKCPROT = VMON_KEY_CODE_DISABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->open = 0U;

    return return_val;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup VMON)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * This function validates input parameters, checks VMON and reset register statuses, and determines the
 * cause of the reset. It updates the status structure and returns the function's success or failure.
 *
 * @retval FSP_SUCCESS                                 Reset factor check completed successfully
 * @retval FSP_ERR_VMON_DIAGNOSTIC_CLEAR_FLAG_FAIL     Failed to clear VMONF and VMONOUTF flags during VMON diagnostic.
 **********************************************************************************************************************/
static fsp_err_t r_vmon_clear_flags (vmon_instance_ctrl_t const * p_ctrl, uint32_t clear_retry_count)
{
    /* Retrieve the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type * p_reg = p_ctrl->p_vmon_reg;

    /* Initialize return value to indicate success by default. */
    fsp_err_t return_val = FSP_SUCCESS;

    /* Attempt to clear the flags, retrying until the VMONF register is reset or retries are exhausted. */
    while (((VMON_CLEAR != p_reg->VMONF) || (VMON_CLEAR != p_reg->VMONOUTF)) && (0U < clear_retry_count)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Set the VMONFC register to clear all status flags. */
        p_reg->VMONFC = BSP_FEATURE_VMON_FC_ENABLE;                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the VMONOUTFC register to enable flag clearing. */
        p_reg->VMONOUTFC = VMON_OUTFC_ENABLE_BIT;                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Decrement the retry count. */
        clear_retry_count--;                                                                              /* PRQA S 1338 # Advisory R-17.8 */
    }

    /* Return FSP_SUCCESS if the flags are cleared (VMONF reset), else return FSP_ERR_ABORTED. */
    if ((VMON_CLEAR == p_reg->VMONF) && (VMON_CLEAR == p_reg->VMONOUTF) && (0U < clear_retry_count))      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return_val = FSP_SUCCESS;
    }
    else
    {
        return_val = FSP_ERR_VMON_DIAGNOSTIC_CLEAR_FLAG_FAIL;
    }

    return return_val;
}

/*******************************************************************************************************************//**
 * Checks the VMON diagnostic results and compares them against the expected flags based on the selected diagnostic mode.
 * The function evaluates the current diagnostic results and ensures that they match the expected result based on the
 * mode set in the extended configuration.
 *
 * @retval FSP_SUCCESS                          Diagnostic results match the expected flags.
 * @retval FSP_ERR_VMON_DIAGNOSTIC_FAIL         VMON diagnostic result does not match the expected value
 * @retval FSP_ERR_VMON_DIAGNOSTIC_VMONOUT_FAIL VMON diagnostic vmonout behavior is incorrect
 *
 **********************************************************************************************************************/
static fsp_err_t r_vmon_check_diagnostic_results (vmon_instance_ctrl_t const * p_ctrl,
                                                  vmon_extended_cfg_t const  * p_extend)
{
    /* Retrieve the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type const * p_reg = p_ctrl->p_vmon_reg;

    uint32_t expected_flag = 0;

    /* Initialize return value to indicate success by default. */
    fsp_err_t return_val = FSP_SUCCESS;

    /* Determine the expected diagnostic flag based on the diagnostic mode. */
#if (1U == BSP_FEATURE_VMON_AWOVDD_AVAILABLE)
    expected_flag = (uint32_t) (((uint32_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos) |
                                (uint32_t) p_extend->diag_awovdd_mode);
#elif (1U == BSP_FEATURE_VMON_VDD2_AVAILABLE)
    expected_flag = (uint32_t) (((uint32_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos) |
                                (uint32_t) p_extend->diag_vdd2_mode);
#else
    expected_flag = (uint32_t) (((uint32_t) p_extend->diag_e0vcc_mode << R_SYS0_A_VMON_VMONDIAG_E0VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_vcc_mode << R_SYS0_A_VMON_VMONDIAG_VCCDIAGL_Pos) |
                                ((uint32_t) p_extend->diag_isovdd_mode << R_SYS0_A_VMON_VMONDIAG_ISOVDDDIAGL_Pos));
#endif

    /* Compare the current diagnostic results with the expected flag. */
    if (expected_flag != p_reg->VMONF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return_val = FSP_ERR_VMON_DIAGNOSTIC_FAIL;
    }
    else if ((VMON_DIAG_VMONOUT_ENABLE == p_extend->diag_vmonout) &&
             (VMON_OUTF_ENABLE_BIT != p_reg->VMONOUTF)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return_val = FSP_ERR_VMON_DIAGNOSTIC_VMONOUT_FAIL;
    }
    else
    {
        return_val = FSP_SUCCESS;
    }

    return return_val;
}

/*******************************************************************************************************************//**
 * Checks the VMON diagnostic results and compares them against the expected flags based on the selected diagnostic mode.
 * The function evaluates the current diagnostic results and ensures that they match the expected result based on the
 * mode set in the extended configuration.
 *
 * @param[in]   p_ctrl   Pointer to the control structure for the VMON instance.
 * @param[in]   p_extend Pointer to the extended configuration that specifies the diagnostic mode to be checked.
 *
 **********************************************************************************************************************/
static void r_vmon_set_reset (vmon_instance_ctrl_t const * p_ctrl, vmon_extended_cfg_t const * p_extend)
{
    /* Retrieve the VMON register address from the control structure. */
    R_SYS0_A_VMON_Type * p_reg = p_ctrl->p_vmon_reg;

    /* Configure the diagnostic mode based on the extended configuration. */
    p_reg->ISOVDDDE =                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                      (uint8_t) (((uint32_t) p_extend->reset_isovdd_mode << R_SYS0_A_VMON_ISOVDDDE_ISOVDDCIRREN_Pos) |
                                 ((uint32_t) p_extend->fbist_isovdd_mask << R_SYS0_A_VMON_ISOVDDDE_ISOVDDFBISTME_Pos));

#if (1U == BSP_FEATURE_VMON_VDD2_AVAILABLE)
    p_reg->VDD2DE =                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    (uint8_t) (((uint32_t) p_extend->reset_vdd2_mode << R_SYS0_A_VMON_VDD2DE_VDD2CIRREN_Pos) |
                               ((uint32_t) p_extend->fbist_vdd2_mask << R_SYS0_A_VMON_VDD2DE_VDD2FBISTME_Pos));
#elif (1U == BSP_FEATURE_VMON_AWOVDD_AVAILABLE)
    p_reg->AWOVDDDE_b.AWOVDDFBISTME = (uint8_t) p_extend->fbist_awovdd_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif
    p_reg->VCCDE_b.VCCCIRREN = (uint8_t) p_extend->reset_vcc_mode;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_reg->E0VCCDE_b.E0VCCCIRREN = (uint8_t) p_extend->reset_e0vcc_mode;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}
