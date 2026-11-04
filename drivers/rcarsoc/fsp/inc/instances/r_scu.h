/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef R_SCU_H
#define R_SCU_H

#include "bsp_api.h"
#include "r8a78000.h"

FSP_HEADER

#include "r_scu_cfg.h"
#include "r_scu_api.h"

/*
 * Audio-DMACpp PDMACHCR request selectors of the SCU and SSI endpoints. The
 * same values are used for SCU0 and SCU1; the Audio-DMACpp instance selects the SCU.
 */
#define R_AUDIO_DMACPP_REQ_SRC_IN(src_id)    (0x2DUL + (uint32_t) (src_id))
#define R_AUDIO_DMACPP_REQ_SRC_OUT(src_id)   (0x2DUL + (uint32_t) (src_id))
#define R_AUDIO_DMACPP_REQ_CMD_OUT(cmd_id)   (0x37UL + (uint32_t) (cmd_id))
/* SSI5..SSI8 (single BUSIF): H'0E..H'11. */
#define R_AUDIO_DMACPP_REQ_SSI_SINGLE(ssi)   (0x0EUL + (uint32_t) (ssi) - 5UL)

/*******************************************************************************************************************//**
 * @addtogroup SCU
 * @{
 **********************************************************************************************************************/

/** SCU instance control block. DO NOT INITIALIZE. Initialization occurs when @ref scu_api_t::open is called. */
typedef struct st_scu_instance_ctrl
{
    uint32_t open;
    scu_cfg_t const * p_cfg;

    R_SCU_Type * p_reg;
    uintptr_t pdma_base;

    R_AUDIO_DMACPP_Type *
        p_dmacpp[SCU_DMACPP_INSTANCE_COUNT];

    scu_src_cfg_t src_cfg[SCU_SRC_CHANNEL_COUNT];
    scu_cmd_cfg_t cmd_cfg[SCU_CMD_CHANNEL_COUNT];

    uint16_t configured_src_mask;
    uint16_t running_src_mask;
    uint8_t  configured_cmd_mask;
    uint8_t  running_cmd_mask;

    uint16_t src_consumed_by_cmd_mask;

    uint32_t prepared_dmacpp_mask[SCU_DMACPP_INSTANCE_COUNT];
    uint32_t running_dmacpp_mask[SCU_DMACPP_INSTANCE_COUNT];

    scu_dmacpp_link_cfg_t
        dmacpp_cfg[SCU_DMACPP_INSTANCE_COUNT]
                   [SCU_DMACPP_LINK_COUNT];

    uint32_t event_mask;

    uint32_t dvc_volume[SCU_CMD_CHANNEL_COUNT]
                       [SCU_AUDIO_CHANNEL_MAX];

    bool dvc_initialized[SCU_CMD_CHANNEL_COUNT];
    bool dvc_muted[SCU_CMD_CHANNEL_COUNT];
    bool mix_initialized[SCU_CMD_CHANNEL_COUNT];

    scu_callback_t       p_callback;
    void               * p_context;
    scu_callback_args_t * p_callback_memory;
} scu_instance_ctrl_t;

/** @cond INC_HEADER_DEFS_SEC */
/** SCU implementation of the @ref SCU_API interface. */
extern const scu_api_t g_scu_on_scu;
/** @endcond */

fsp_err_t R_SCU_Open(scu_ctrl_t * const p_ctrl,
                     scu_cfg_t const * const p_cfg);

fsp_err_t R_SCU_Close(scu_ctrl_t * const p_ctrl);

fsp_err_t R_SCU_SrcConfigure(scu_ctrl_t * const p_ctrl,
                             uint8_t src_id,
                             scu_src_cfg_t const * const p_cfg);

fsp_err_t R_SCU_CmdConfigure(scu_ctrl_t * const p_ctrl,
                             uint8_t cmd_id,
                             scu_cmd_cfg_t const * const p_cfg);

fsp_err_t R_SCU_DmacppConfigure(
    scu_ctrl_t * const p_ctrl,
    scu_dmacpp_link_cfg_t const * const p_cfg);

fsp_err_t R_SCU_Prepare(scu_ctrl_t * const p_ctrl,
                        scu_resource_set_t const * const p_resources);

fsp_err_t R_SCU_Start(scu_ctrl_t * const p_ctrl,
                      scu_resource_set_t const * const p_resources);

fsp_err_t R_SCU_Stop(scu_ctrl_t * const p_ctrl,
                     scu_resource_set_t const * const p_resources);

fsp_err_t R_SCU_Reset(scu_ctrl_t * const p_ctrl,
                      scu_resource_set_t const * const p_resources);

fsp_err_t R_SCU_VolumeSet(scu_ctrl_t * const p_ctrl,
                          uint8_t dvc_id,
                          int32_t left_mdB,
                          int32_t right_mdB);

fsp_err_t R_SCU_MuteSet(scu_ctrl_t * const p_ctrl,
                        uint8_t dvc_id,
                        bool mute);

fsp_err_t R_SCU_MixerGainSet(scu_ctrl_t * const p_ctrl,
                             uint8_t cmd_id,
                             uint8_t input_id,
                             int32_t gain_mdB);

fsp_err_t R_SCU_StatusGet(scu_ctrl_t * const p_ctrl,
                          scu_status_t * const p_status);

fsp_err_t R_SCU_ErrorsClear(scu_ctrl_t * const p_ctrl,
                            uint32_t error_mask);

fsp_err_t R_SCU_EventMaskSet(scu_ctrl_t * const p_ctrl,
                             uint32_t event_mask);

fsp_err_t R_SCU_CallbackSet(
    scu_ctrl_t * const p_ctrl,
    scu_callback_t p_callback,
    void * const p_context,
    scu_callback_args_t * const p_callback_memory);

/** @} (end addtogroup SCU) */

/* Internal interrupt processing, called by the OS integration layer. */
void r_scu_src_irq_process(scu_instance_ctrl_t * p_ctrl, uint8_t src_id);
void r_scu_cmd_irq_process(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_id);

FSP_FOOTER

#endif
