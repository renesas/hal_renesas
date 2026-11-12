/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 *
 * SPDX-License-Identifier: MIT
 *
 */

#ifndef R_UCIE_HDMA_H_
#define R_UCIE_HDMA_H_

#include "ucie_common.h"

/* HDMA_EN */
#define HDMA_EN_ENABLE      UCIE_BIT(0)
#define HDMA_EN_DISABLE     (0U)

/* HDMA_INT_SETUP */
#define HDMA_INT_SETUP_RSIE         UCIE_BIT(3)
#define HDMA_INT_SETUP_LSIE         UCIE_BIT(4)
#define HDMA_INT_SETUP_RAIE         UCIE_BIT(5)
#define HDMA_INT_SETUP_LAIE         UCIE_BIT(6)

/* HDMA_DOORBELL */
#define HDMA_DOORBELL_DB_START      UCIE_BIT(0) /* HDMA Write Channel Doorbell Start */
#define HDMA_DOORBELL_DB_STOP       UCIE_BIT(1) /* HDMA Write Channel Doorbell Stop */

/* HDMA_STATUS_OFF */
#define HDMA_STATUS_RUNNING         (0x1U)
#define HDMA_STATUS_ABORTED         (0x2U)
#define HDMA_STATUS_STOPPED         (0x3U)

/* HDMA_INT_CLEAR_OFF */
#define HDMA_INT_ABORT_CLEAR        UCIE_BIT(2) /* Setting this field clears the ABORT and ERROR fields of the HDMA_INT_STATUS_OFF_WRCH_i register. */
#define HDMA_INT_WATERMARK_CLEAR    UCIE_BIT(1) /* Setting this field clears the WATERMARK field of the HDMA_INT_STATUS_OFF_WRCH_i register */
#define HDMA_INT_STOP_CLEAR         UCIE_BIT(0) /* Setting this field clears the STOP field of the HDMA_INT_STATUS_OFF_WRCH_i register. */
#define HDMA_INT_CLR_ABORT_WATERMARK_STOP_FIELD   (0x7U) /* Clear ABORT, ERROR, WATERMARK, and STOP fields */

#endif // R_UCIE_HDMA_H_
