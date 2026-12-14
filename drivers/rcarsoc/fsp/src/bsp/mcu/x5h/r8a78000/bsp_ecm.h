/*
* Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*
 * Per-device ECM definitions required by the shared FSP ECM headers (r_ecm_api.h, r_ecm.h).
 *
 * Included from bsp_api_override.h, so they are visible before the ECM API header body.
 */

#ifndef BSP_ECM_H
#define BSP_ECM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Number of ECM error sources: 32 sources in each of the ECM_INSTANCE_MAX banks (see r_ecm_api.h). */
#define ECM_ERROR_SOURCE_MAX    (ECM_INSTANCE_MAX * 32U)

/* ECM register constants. */
#define R_ECM0_ERROR_SOURCE_BITS_PER_REGISTER          (32U)
#define R_ECM0_ERROR_SOURCE_BIT_MASK(bit)              (1UL << (bit))

/* ECMWPCNTR write-protection keys. */
#define R_ECM0_ECMWPCNTR_PROTECT                       (0xACCE0000UL)
#define R_ECM0_ECMWPCNTR_UNPROTECT                     (0xACCE0001UL)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** ECM error source number: (bank * 32) + bit, from 0 to ECM_ERROR_SOURCE_MAX - 1. */
typedef uint32_t ecm_error_source_t;

/** Pin identifier type behind ecm_errorout_pin_t.  The error output is not routed through IOPORT. */
typedef uint16_t bsp_io_port_pin_t;

#ifdef __cplusplus
}
#endif

#endif                                 /* BSP_ECM_H */
