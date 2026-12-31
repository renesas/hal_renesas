/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef RP_BSP_ECM_H_
#define RP_BSP_ECM_H_

#include "bsp_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Clear the error status flag of an ECM (Error Control Module) error source.
 *
 * This is a Zephyr integration helper. The RH850 U2x FSP lists the ECM error
 * sources but does not expose an API to clear their status. This helper keeps
 * the register access in the HAL layer.
 *
 * The flag is set even if the error source is masked in the ECM, and an
 * External Reset does not clear it.
 *
 * This function can be called from an ISR and from any core.
 *
 * @param[in] source ECM error source, ECM_ERROR_SOURCE_*.
 *
 * @retval FSP_SUCCESS              The error status flag was cleared.
 * @retval FSP_ERR_INVALID_ARGUMENT The device has no such error source.
 */
fsp_err_t RP_BSP_EcmErrorStatusClear(ecm_error_source_t source);

#ifdef __cplusplus
}
#endif

#endif /* RP_BSP_ECM_H_ */
