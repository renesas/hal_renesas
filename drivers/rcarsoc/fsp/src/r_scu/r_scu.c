/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <string.h>
#include "r_scu.h"
#include "bsp_delay.h"

#define SCU_OPEN    (0x53435530UL)

static fsp_err_t r_scu_src_configure(scu_instance_ctrl_t * p_ctrl,
                              uint8_t src_id,
                              scu_src_cfg_t const * p_cfg);

static fsp_err_t r_scu_src_start(scu_instance_ctrl_t * p_ctrl, uint16_t src_mask);
static void      r_scu_src_stop(scu_instance_ctrl_t * p_ctrl, uint16_t src_mask);
static void      r_scu_src_reset(scu_instance_ctrl_t * p_ctrl, uint16_t src_mask);

static fsp_err_t r_scu_cmd_configure(scu_instance_ctrl_t * p_ctrl,
                              uint8_t cmd_id,
                              scu_cmd_cfg_t const * p_cfg);

static fsp_err_t r_scu_cmd_start(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_mask);
static void      r_scu_cmd_stop(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_mask);
static void      r_scu_cmd_reset(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_mask);

static fsp_err_t r_scu_cmd_volume_set(scu_instance_ctrl_t * p_ctrl,
                               uint8_t dvc_id,
                               int32_t left_mdB,
                               int32_t right_mdB);

static fsp_err_t r_scu_cmd_mute_set(scu_instance_ctrl_t * p_ctrl,
                             uint8_t dvc_id,
                             bool mute);

static fsp_err_t r_scu_cmd_mixer_gain_set(scu_instance_ctrl_t * p_ctrl,
                                   uint8_t cmd_id,
                                   uint8_t input_id,
                                   int32_t gain_mdB);

static fsp_err_t r_scu_dmacpp_configure(scu_instance_ctrl_t * p_ctrl,
                                 scu_dmacpp_link_cfg_t const * p_cfg);

static fsp_err_t r_scu_dmacpp_start(scu_instance_ctrl_t * p_ctrl,
                             scu_resource_set_t const * p_resources);

static fsp_err_t r_scu_dmacpp_stop(scu_instance_ctrl_t * p_ctrl,
                            scu_resource_set_t const * p_resources);

static void      r_scu_dmacpp_reset(scu_instance_ctrl_t * p_ctrl,
                             scu_resource_set_t const * p_resources);

static fsp_err_t r_scu_src_parameters_calculate(uint8_t src_id,
                                         scu_src_cfg_t const * p_cfg,
                                         uint32_t * p_intifs,
                                         uint16_t * p_bufdata,
                                         uint16_t * p_ijecsize);

static fsp_err_t r_scu_volume_convert(int32_t volume_mdB, uint32_t * p_value);

static fsp_err_t r_scu_timing_value_get(scu_timing_cfg_t const * p_cfg,
                                 uint32_t * p_value);

static fsp_err_t r_scu_channel_map_get(uint8_t const * p_map,
                                uint8_t channels,
                                bool enable,
                                bool stereo_only,
                                uint32_t * p_value);

static bool r_scu_resources_valid(scu_resource_set_t const * p_resources);

/*
 * Return true if the output of SRC 'src_id' reaches the CMD inside the SCU when the SRC feeds a CMD.
 * For SRC0 to SRC6 and SRC9 only the input start flag is set, and for SRC7 and SRC8 the input and
 * output start flags are set together.
 */
static inline bool r_scu_src_cmd_route_internal(uint8_t src_id)
{
    return (src_id <= 6U) || (9U == src_id);
}

/*
 * Return true if CMD input 'input' carries audio data for the route
 * selected by p_cfg->cmd_case.
 *
 * CMD[p]_[n]_ROUTE_SELECT has no "not connected" encoding (0 selects
 * SRC00), so the input selectors of unused inputs must be ignored:
 * case CTU -> MIX -> DVC uses inputs 0 to 3, and case INPUTk -> DVC
 * uses input k only.
 */
static inline bool r_scu_cmd_input_used(scu_cmd_cfg_t const * p_cfg,
                                        uint8_t input)
{
    if (SCU_CMD_CASE_CTU_MIX_DVC == p_cfg->cmd_case)
    {
        return true;
    }

    return input == (uint8_t) ((uint32_t) p_cfg->cmd_case -
                               (uint32_t) SCU_CMD_CASE_INPUT0_DVC);
}

static fsp_err_t r_scu_channel_map_get(uint8_t const * p_map,
                                uint8_t channels,
                                bool enable,
                                bool stereo_only,
                                uint32_t * p_value)
{
    FSP_ASSERT(NULL != p_value);

    if (stereo_only)
    {
        if ((1U != channels) && (2U != channels))
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        uint32_t value = R_SCU_SRC_DALIGN_IDENTITY_2CH;

        if (enable)
        {
            for (uint8_t place = 0U; place < channels; place++)
            {
                if (p_map[place] >= channels)
                {
                    return FSP_ERR_INVALID_ARGUMENT;
                }

                uint32_t shift = (uint32_t) place * 4U;

                value &= ~(1UL << shift);
                value |=
                    ((uint32_t) p_map[place] & 1UL) << shift;
            }
        }

        *p_value = value;
        return FSP_SUCCESS;
    }

    if (!((1U == channels) ||
          (2U == channels) ||
          (4U == channels) ||
          (6U == channels) ||
          (8U == channels)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    uint32_t value = R_SCU_SRC_DALIGN_IDENTITY_8CH;

    if (enable)
    {
        for (uint8_t place = 0U; place < channels; place++)
        {
            if (p_map[place] >= channels)
            {
                return FSP_ERR_INVALID_ARGUMENT;
            }

            uint32_t shift = (uint32_t) place * 4U;

            value &= ~(0x7UL << shift);
            value |=
                ((uint32_t) p_map[place] & 0x7UL) << shift;
        }
    }

    *p_value = value;

    return FSP_SUCCESS;
}

static bool r_scu_timing_source_valid(scu_timing_source_t source)
{
    switch (source)
    {
        case SCU_TIMING_AUDIO_CLKA:
        case SCU_TIMING_AUDIO_CLKB:
        case SCU_TIMING_AUDIO_CLKC:
        case SCU_TIMING_BRGA:
        case SCU_TIMING_BRGB:
        case SCU_TIMING_SSI_WS0:
        case SCU_TIMING_SSI_WS1:
        case SCU_TIMING_SSI_WS2:
        case SCU_TIMING_SSI_WS3:
        case SCU_TIMING_SSI_WS4:
        case SCU_TIMING_SSI_WS5:
        case SCU_TIMING_SSI_WS6:
        case SCU_TIMING_SSI_WS7:
        case SCU_TIMING_SSI_WS9:
        case SCU_TIMING_AVB0:
        case SCU_TIMING_AVB1:
        case SCU_TIMING_AVB2:
        case SCU_TIMING_AVB3:
        case SCU_TIMING_AVB4:
        case SCU_TIMING_AVB5:
        case SCU_TIMING_AVB6:
        case SCU_TIMING_AVB7:
            return true;

        default:
            return false;
    }
}

static bool r_scu_timing_is_ssi_ws(scu_timing_source_t source)
{
    return ((source >= SCU_TIMING_SSI_WS0) &&
            (source <= SCU_TIMING_SSI_WS9));
}

static fsp_err_t r_scu_timing_value_get(scu_timing_cfg_t const * p_cfg,
                                 uint32_t * p_value)
{
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_value);

    if ((!r_scu_timing_source_valid(p_cfg->source)) ||
        (p_cfg->divider > 29U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (r_scu_timing_is_ssi_ws(p_cfg->source) &&
        (0U != p_cfg->divider))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    *p_value =
        (p_cfg->use_other_ssiu ?
         R_SCU_TIMSEL_WS_SEL_Msk : 0U) |
        (((uint32_t) p_cfg->source <<
          R_SCU_TIMSEL_DIVCLK_Pos) &
         R_SCU_TIMSEL_DIVCLK_Msk) |
        (((uint32_t) p_cfg->divider <<
          R_SCU_TIMSEL_DIVRATIO_Pos) &
         R_SCU_TIMSEL_DIVRATIO_Msk);

    return FSP_SUCCESS;
}

/*
 * Multiply two unsigned Q2.30 fixed-point values with rounding.
 * The caller guarantees that the product fits in 64 bits.
 */
static uint64_t r_scu_q30_mul(uint64_t a, uint64_t b)
{
    return ((a * b) + (1ULL << 29)) >> 30;
}

static fsp_err_t r_scu_volume_convert(int32_t volume_mdB,
                               uint32_t * p_value)
{
    FSP_ASSERT(NULL != p_value);

    if ((volume_mdB < -120000) ||
        (volume_mdB > 18000) ||
        (0 != (volume_mdB % 125)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /*
     * VOLVAL is an unsigned 3.20 fixed-point gain (bit 23 is the sign
     * bit and must be 0): VOLVAL = round(2^20 * 10^(dB / 20)).
     *
     * The gain is 10^(+-0.125/20) raised to the number of 0.125 dB
     * steps. Binary exponentiation keeps the rounding error below one
     * VOLVAL LSB over the full -120 dB to +18 dB range, whereas
     * repeated multiplication accumulates the error of up to 960
     * roundings.
     *
     * Q2.30 constants:
     *   round(2^30 * 10^(-0.125 / 20)) = 1058400094
     *   round(2^30 * 10^(+0.125 / 20)) = 1089305935
     *
     * Overflow: every product computed below is itself a gain of at
     * most 10^(18 / 20) < 8 in Q4.60 (a partial result, or a squared
     * base that is still needed), so it stays below 8 * 2^60 = 2^63.
     */
    uint32_t steps  = (uint32_t) ((volume_mdB < 0) ? -volume_mdB : volume_mdB) / 125U;
    uint64_t base   = (volume_mdB < 0) ? 1058400094ULL : 1089305935ULL;
    uint64_t factor = 1ULL << 30;

    while (0U != steps)
    {
        if (0U != (steps & 1U))
        {
            factor = r_scu_q30_mul(factor, base);
        }

        steps >>= 1;

        if (0U != steps)
        {
            base = r_scu_q30_mul(base, base);
        }
    }

    uint64_t value = ((factor << 20) + (1ULL << 29)) >> 30;

    /*
     * Bit 23 is the sign bit and must be 0.
     * +18 dB is about x7.943, which is still below 0x800000.
     */
    if (value > R_SCU_DVC_VOL_VALUE_Msk)
    {
        value = R_SCU_DVC_VOL_VALUE_Msk;
    }

    *p_value = (uint32_t) value;

    return FSP_SUCCESS;
}

static bool r_scu_resources_valid(scu_resource_set_t const * p_resources)
{
    if (NULL == p_resources)
    {
        return false;
    }

    if (0U != (p_resources->src_mask & ~SCU_SRC_MASK_ALL))
    {
        return false;
    }

    if (0U != (p_resources->cmd_mask & ~SCU_CMD_MASK_ALL))
    {
        return false;
    }

    for (uint32_t i = 0; i < SCU_DMACPP_INSTANCE_COUNT; i++)
    {
        if (0U != (p_resources->dmacpp_mask[i] & ~SCU_DMACPP_MASK_ALL))
        {
            return false;
        }
    }

    return true;
}

static bool r_scu_ratio_less(uint32_t out_rate,
                             uint32_t in_rate,
                             uint32_t numerator,
                             uint32_t denominator)
{
    return ((uint64_t) out_rate * denominator) <
           ((uint64_t) in_rate * numerator);
}

static fsp_err_t r_scu_src_parameters_calculate(uint8_t src_id,
                                         scu_src_cfg_t const * p_cfg,
                                         uint32_t * p_intifs,
                                         uint16_t * p_bufdata,
                                         uint16_t * p_ijecsize)
{
    uint32_t max_rate = 192000U;
    uint32_t minimum_denominator = 6U;

    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_intifs);
    FSP_ASSERT(NULL != p_bufdata);
    FSP_ASSERT(NULL != p_ijecsize);

    if ((0U == p_cfg->input_rate_hz) || (0U == p_cfg->output_rate_hz))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((p_cfg->input_rate_hz < 8000U) || (p_cfg->output_rate_hz < 8000U) ||
        (p_cfg->input_rate_hz > 192000U) || (p_cfg->output_rate_hz > 192000U))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if (!((1U == p_cfg->channels) || (2U == p_cfg->channels) ||
          (4U == p_cfg->channels) || (6U == p_cfg->channels) ||
          (8U == p_cfg->channels)))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if ((2U == src_id) || (src_id >= 5U))
    {
        if (p_cfg->channels > 2U)
        {
            return FSP_ERR_UNSUPPORTED;
        }
    }
    else if ((1U == src_id) || (3U == src_id) || (4U == src_id))
    {
        if (6U == p_cfg->channels)
        {
            max_rate = 128000U;
            minimum_denominator = 2U;
        }
        else if (8U == p_cfg->channels)
        {
            max_rate = 96000U;
            minimum_denominator = 2U;
        }
        else if (4U == p_cfg->channels)
        {
            minimum_denominator = 4U;
        }
    }
    else if ((0U == src_id) && (p_cfg->channels >= 4U))
    {
        minimum_denominator = 4U;
    }

    if ((p_cfg->input_rate_hz > max_rate) || (p_cfg->output_rate_hz > max_rate))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if (((uint64_t) p_cfg->output_rate_hz * minimum_denominator <
         p_cfg->input_rate_hz) ||
        ((uint64_t) p_cfg->output_rate_hz >
         ((uint64_t) p_cfg->input_rate_hz * 6U)))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    *p_intifs = (uint32_t) (((uint64_t) p_cfg->input_rate_hz << 22) /
                            p_cfg->output_rate_hz);

    if (*p_intifs > R_SCU_IFSVR_INTIFS_Msk)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if (r_scu_ratio_less(p_cfg->output_rate_hz, p_cfg->input_rate_hz, 1U, 4U))
    {
        *p_ijecsize = 0x60U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x240U : 0x180U;
    }
    else if (r_scu_ratio_less(p_cfg->output_rate_hz, p_cfg->input_rate_hz, 1U, 3U))
    {
        *p_ijecsize = 0x40U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x180U : 0x100U;
    }
    else if (r_scu_ratio_less(p_cfg->output_rate_hz, p_cfg->input_rate_hz, 1U, 2U))
    {
        *p_ijecsize = 0x30U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x120U : 0x0C0U;
    }
    else if (r_scu_ratio_less(p_cfg->output_rate_hz, p_cfg->input_rate_hz, 2U, 3U))
    {
        *p_ijecsize = 0x20U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x0C0U : 0x080U;
    }
    else if (r_scu_ratio_less(p_cfg->output_rate_hz, p_cfg->input_rate_hz, 1U, 1U))
    {
        *p_ijecsize = 0x20U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x090U : 0x060U;
    }
    else
    {
        *p_ijecsize = 0x20U;
        *p_bufdata  = (src_id >= 5U && src_id <= 8U) ? 0x060U : 0x040U;
    }

    return FSP_SUCCESS;
}

static bool r_scu_src_is_stereo_only(uint8_t src_id)
{
    return ((2U == src_id) || (src_id >= 5U));
}

static fsp_err_t r_scu_src_bit_width_get(scu_audio_bit_width_t width,
                                         uint32_t * p_otbl)
{
    FSP_ASSERT(NULL != p_otbl);

    switch (width)
    {
        case SCU_AUDIO_BIT_WIDTH_24:
            *p_otbl = R_SCU_ADINR_OTBL_24BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_22:
            *p_otbl = R_SCU_ADINR_OTBL_22BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_20:
            *p_otbl = R_SCU_ADINR_OTBL_20BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_18:
            *p_otbl = R_SCU_ADINR_OTBL_18BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_16:
            *p_otbl = R_SCU_ADINR_OTBL_16BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_8:
            *p_otbl = R_SCU_ADINR_OTBL_8BIT;
            break;

        default:
            return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_src_configure(scu_instance_ctrl_t * p_ctrl,
                              uint8_t src_id,
                              scu_src_cfg_t const * p_cfg)
{
    fsp_err_t err;
    uint32_t intifs;
    uint16_t bufdata;
    uint16_t ijecsize;
    uint32_t otbl;
    uint32_t timing_in;
    uint32_t timing_out;
    uint32_t dalign;

    R_SCU_SRC_Type * p_src;

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);

    if (src_id >= SCU_SRC_CHANNEL_COUNT)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((p_cfg->input_shift > 15U) ||
        (p_cfg->output_shift > 15U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((SCU_SRC_MODE_ASYNCHRONOUS != p_cfg->mode) &&
        (SCU_SRC_MODE_SYNCHRONOUS != p_cfg->mode))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (SCU_SRC_MODE_SYNCHRONOUS == p_cfg->mode)
    {
        if (p_cfg->sync_input == p_cfg->sync_output)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        if (p_cfg->fast_ijc_enable)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        if (p_cfg->sync_input || p_cfg->sync_output)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    err = r_scu_src_parameters_calculate(src_id,
                                         p_cfg,
                                         &intifs,
                                         &bufdata,
                                         &ijecsize);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_src_bit_width_get(p_cfg->bit_width, &otbl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_timing_value_get(&p_cfg->input_timing, &timing_in);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_timing_value_get(&p_cfg->output_timing, &timing_out);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_channel_map_get(p_cfg->channel_map,
                                p_cfg->channels,
                                p_cfg->channel_map_enable,
                                r_scu_src_is_stereo_only(src_id),
                                &dalign);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (!p_cfg->sync_output)
    {
        for (uint8_t cmd = 0U; cmd < SCU_CMD_CHANNEL_COUNT; cmd++)
        {
            scu_cmd_cfg_t const * p_cmd_cfg = &p_ctrl->cmd_cfg[cmd];

            if ((0U != (p_ctrl->running_cmd_mask & (1U << cmd))) &&
                p_cmd_cfg->synchronous_timing_from_src &&
                (src_id == p_cmd_cfg->synchronous_src_id))
            {
                return FSP_ERR_IN_USE;
            }
        }
    }
    p_src = &p_ctrl->p_reg->SRC[src_id];

    /* Transfer must stop before format/rate/route. */
    p_src->CONTROL.WORD = 0U;

    /* Reset SRC: 0=reset, 1=release. */
    p_src->SWRSR.WORD = 0U;
    p_src->SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;

    /*
     * Keep SRC processing in the initialization state (INIT = 1, also the
     * reset value). SRCIR is set up when the transfer is started, so INIT is
     * only released in r_scu_src_start().
     */
    p_src->SRCIR.WORD = R_SCU_INIT_Msk;

    /* The input/output timing is selected first. */
    p_src->IN_TIMSEL.WORD  = timing_in;
    p_src->OUT_TIMSEL.WORD = timing_out;

    p_src->in_BUSIF_MODE.WORD =
        R_SCU_BUSIF_DMA_Msk |
        (((uint32_t) p_cfg->input_shift <<
          R_SCU_BUSIF_SHIFT_NUM_Pos) &
         R_SCU_BUSIF_SHIFT_NUM_Msk) |
        (p_cfg->input_shift_right ?
         R_SCU_BUSIF_SHIFT_DIR_Msk : 0U);

    p_src->out_BUSIF_MODE.WORD =
        R_SCU_BUSIF_DMA_Msk |
        (((uint32_t) p_cfg->output_shift <<
          R_SCU_BUSIF_SHIFT_NUM_Pos) &
         R_SCU_BUSIF_SHIFT_NUM_Msk) |
        (p_cfg->output_shift_right ?
         R_SCU_BUSIF_SHIFT_DIR_Msk : 0U);

    p_src->BUSIF_DALIGN.WORD = dalign;

    p_src->MODE.WORD =
        R_SCU_MODE_SRC_Msk |
        (p_cfg->sync_input ?
         R_SCU_MODE_SYNC_IN_Msk : 0U) |
        (p_cfg->sync_output ?
         R_SCU_MODE_SYNC_OUT_Msk : 0U) |
        (p_cfg->zero_on_underflow ?
         R_SCU_MODE_UF_ZERO_Msk : 0U);

    p_src->ADINR.WORD =
        (((uint32_t) otbl << R_SCU_ADINR_OTBL_Pos) &
         R_SCU_ADINR_OTBL_Msk) |
        (((uint32_t) p_cfg->channels <<
          R_SCU_ADINR_CHNUM_Pos) &
         R_SCU_ADINR_CHNUM_Msk);

    /*
     * SRCCR fixed bits 16,12,8,4 must be equal 1.
     */
    p_src->SRCCR.WORD =
        R_SCU_SRCCR_FIXED_Msk |
        ((SCU_SRC_MODE_SYNCHRONOUS == p_cfg->mode) ?
         R_SCU_SRCCR_SRCMD_Msk : 0U);

    p_src->IFSVR.WORD =
        intifs & R_SCU_IFSVR_INTIFS_Msk;

    p_src->IFSCR.WORD = R_SCU_IFSCR_INTIFSEN_Msk;

    if (p_cfg->fast_ijc_enable)
    {
        p_src->IFSCR.WORD =
            R_SCU_IFSCR_INTIFSEN_Msk |
            R_SCU_IFSCR_FAST_IJC_Msk |
            (((uint32_t) R_SCU_IFSCR_FAST_STABLE_FIXED <<
              R_SCU_IFSCR_FAST_STABLE_Pos) &
             R_SCU_IFSCR_FAST_STABLE_Msk) |
            (((uint32_t) R_SCU_IFSCR_FAST_RESTART_FIXED <<
              R_SCU_IFSCR_FAST_RESTART_Pos) &
             R_SCU_IFSCR_FAST_RESTART_Msk);
    }

    p_src->BSDSR.WORD =
        (((uint32_t) bufdata << R_SCU_BSDSR_BUFDATA_Pos) &
         R_SCU_BSDSR_BUFDATA_Msk);

    p_src->BSISR.WORD =
        (((uint32_t) R_SCU_BSISR_IJECPREC_FIXED <<
          R_SCU_BSISR_IJECPREC_Pos) &
         R_SCU_BSISR_IJECPREC_Msk) |
        (((uint32_t) ijecsize <<
          R_SCU_BSISR_IJECSIZE_Pos) &
         R_SCU_BSISR_IJECSIZE_Msk);

    /*
     * Reset the SRC-attached DVC and keep it in the initialization state
     * (DVUIR = 1) until the transfer starts.
     * All DVC functions are left asleep (DVUCR = 0), so a non-bypassed
     * SRC_DVC passes data at unity gain.
     */
    p_src->DVC.SWRSR.WORD = 0U;
    p_src->DVC.SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;
    p_src->DVC.DVUIR.WORD = R_SCU_INIT_Msk;

    p_src->DVC.ADINR.WORD = p_src->ADINR.WORD;
    p_src->DVC.DVUCR.WORD = 0U;
    p_src->DVC.DVUER.WORD = 0U;

    p_src->DVC.DVUCR2.WORD =
        p_cfg->dvc_bypass ?
        R_SCU_DVC_DVUCR2_BYPASS_Msk : 0U;

    p_ctrl->src_cfg[src_id] = *p_cfg;
    p_ctrl->configured_src_mask |=
        (uint16_t) (1U << src_id);

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_src_start(scu_instance_ctrl_t * p_ctrl,
                          uint16_t src_mask)
{
    for (uint8_t id = 0U; id < SCU_SRC_CHANNEL_COUNT; id++)
    {
        uint16_t const bit = (uint16_t) (1U << id);

        if (0U == (src_mask & bit))
        {
            continue;
        }

        R_SCU_SRC_Type * p_src = &p_ctrl->p_reg->SRC[id];
        uint32_t control = 0U;

        /*
         * Keep initialization asserted before releasing processing.
         * Read back the DVC register to order the MMIO writes.
         */
        p_src->SRCIR.WORD     = R_SCU_INIT_Msk;
        p_src->DVC.DVUIR.WORD = R_SCU_INIT_Msk;
        (void) p_src->DVC.DVUIR.WORD;

        p_src->SRCIR.WORD = 0U;

        /* Release the SRC-attached DVC from the initialization state. */
        p_src->DVC.DVUIR.WORD = 0U;

        (void) p_src->DVC.DVUIR.WORD;

        bool const cmd_internal_route =
            (0U != (p_ctrl->src_consumed_by_cmd_mask & bit)) &&
            r_scu_src_cmd_route_internal(id);

        /*
         * Set the start bit of the transfer destination (out) first, then the
         * transfer source (in).
         */
        if (!cmd_internal_route)
        {
            control = R_SCU_CONTROL_START_OUT_Msk;
            p_src->CONTROL.WORD = control;
        }

        control |= R_SCU_CONTROL_START_IN_Msk;
        p_src->CONTROL.WORD = control;
    }

    p_ctrl->running_src_mask |= src_mask;

    return FSP_SUCCESS;
}

static void r_scu_src_stop(scu_instance_ctrl_t * p_ctrl, uint16_t src_mask)
{
    for (uint8_t id = 0U; id < SCU_SRC_CHANNEL_COUNT; id++)
    {
        if (0U != (src_mask & (uint16_t) (1U << id)))
        {
            R_SCU_SRC_Type * p_src = &p_ctrl->p_reg->SRC[id];

            /*
             * Clear the start bit of the transfer destination (out) first, then
             * the transfer source (in), then set INIT of the SRC and its SRC_DVC.
             */
            p_src->CONTROL.WORD   = p_src->CONTROL.WORD & ~R_SCU_CONTROL_START_OUT_Msk;
            p_src->CONTROL.WORD   = 0U;
            p_src->SRCIR.WORD     = R_SCU_INIT_Msk;
            p_src->DVC.DVUIR.WORD = R_SCU_INIT_Msk;
        }
    }

    p_ctrl->running_src_mask &= (uint16_t) ~src_mask;
}

static void r_scu_src_reset(scu_instance_ctrl_t * p_ctrl, uint16_t src_mask)
{
    for (uint8_t id = 0U; id < SCU_SRC_CHANNEL_COUNT; id++)
    {
        uint16_t const bit = (uint16_t) (1U << id);

        if (0U == (src_mask & bit))
        {
            continue;
        }

        R_SCU_SRC_Type * p_src = &p_ctrl->p_reg->SRC[id];

        p_src->CONTROL.WORD = 0U;

        p_src->DVC.SWRSR.WORD = 0U;
        p_src->SWRSR.WORD     = 0U;

        p_src->DVC.SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;
        p_src->SWRSR.WORD     = R_SCU_SWRSR_SWRST_Msk;

        p_ctrl->configured_src_mask &= (uint16_t) ~bit;
        p_ctrl->src_consumed_by_cmd_mask &= (uint16_t) ~bit;
    }
}

static bool r_scu_cmd_channel_count_valid(uint8_t channels)
{
    return ((1U == channels) ||
            (2U == channels) ||
            (4U == channels) ||
            (6U == channels) ||
            (8U == channels));
}

static fsp_err_t r_scu_cmd_bit_width_get(scu_audio_bit_width_t width,
                                         uint32_t * p_otbl)
{
    switch (width)
    {
        case SCU_AUDIO_BIT_WIDTH_24:
            *p_otbl = R_SCU_ADINR_OTBL_24BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_22:
            *p_otbl = R_SCU_ADINR_OTBL_22BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_20:
            *p_otbl = R_SCU_ADINR_OTBL_20BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_18:
            *p_otbl = R_SCU_ADINR_OTBL_18BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_16:
            *p_otbl = R_SCU_ADINR_OTBL_16BIT;
            break;

        case SCU_AUDIO_BIT_WIDTH_8:
            *p_otbl = R_SCU_ADINR_OTBL_8BIT;
            break;

        default:
            return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

static void r_scu_cmd_route_mask_rebuild(scu_instance_ctrl_t * p_ctrl);

static fsp_err_t r_scu_ctu_validate(scu_ctu_cfg_t const * p_cfg)
{
    if ((!r_scu_cmd_channel_count_valid(p_cfg->channels)) ||
        (p_cfg->matrix_row_count > 4U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    for (uint8_t channel = 0U;
         channel < SCU_AUDIO_CHANNEL_MAX;
         channel++)
    {
        if (p_cfg->output_select[channel] > R_SCU_CTU_SELOT_MATRIX_ROW3)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    return FSP_SUCCESS;
}

static void r_scu_ctu_configure(R_SCU_CTU_Type * p_ctu,
                                scu_ctu_cfg_t const * p_cfg)
{
    p_ctu->SWRSR.WORD = 0U;
    p_ctu->SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;
    p_ctu->CTUIR.WORD = R_SCU_INIT_Msk;

    p_ctu->ADINR.WORD =
        (uint32_t) p_cfg->channels & R_SCU_ADINR_CHNUM_Msk;

    p_ctu->SCMDR.WORD =
        (uint32_t) p_cfg->matrix_row_count &
        R_SCU_CTU_SCMDR_SCMD_Msk;

    uint32_t cpmdr = 0U;

    for (uint8_t channel = 0U;
         channel < SCU_AUDIO_CHANNEL_MAX;
         channel++)
    {
        cpmdr |=
            (((uint32_t) p_cfg->output_select[channel] <<
              R_SCU_CTU_CPMDR_SELOT_Pos(channel)) &
             R_SCU_CTU_CPMDR_SELOT_Msk(channel));
    }

    p_ctu->CPMDR.WORD = cpmdr;

    for (uint8_t row = 0U; row < 4U; row++)
    {
        for (uint8_t channel = 0U;
             channel < SCU_AUDIO_CHANNEL_MAX;
             channel++)
        {
            p_ctu->SV[row][channel].WORD =
                p_cfg->scale[row][channel] &
                R_SCU_CTU_SV_VALUE_Msk;
        }
    }

    /* INIT stays 1 until the transfer starts. */
}

static fsp_err_t r_scu_mix_validate(scu_mix_cfg_t const * p_cfg)
{
    if (!r_scu_cmd_channel_count_valid(p_cfg->channels))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((p_cfg->mode > SCU_MIX_MODE_RAMP) ||
        (p_cfg->ramp_up > 10U) ||
        (p_cfg->ramp_down > 10U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    for (uint8_t input = 0U; input < SCU_MIX_INPUT_COUNT; input++)
    {
        if (p_cfg->gain[input] > 0x3FFU)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    return FSP_SUCCESS;
}

static void r_scu_mix_configure(R_SCU_MIX_Type * p_mix,
                                scu_mix_cfg_t const * p_cfg)
{
    p_mix->SWRSR.WORD = 0U;
    p_mix->SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;
    p_mix->MIXIR.WORD = R_SCU_INIT_Msk;

    p_mix->ADINR.WORD =
        (uint32_t) p_cfg->channels & R_SCU_ADINR_CHNUM_Msk;

    p_mix->MIXMR.WORD =
        (SCU_MIX_MODE_RAMP == p_cfg->mode) ?
        R_SCU_MIX_MIXMR_MIXMODE_Msk : 0U;

    p_mix->MVPDR.WORD =
        (((uint32_t) p_cfg->ramp_up <<
          R_SCU_MIX_MVPDR_MXPDUP_Pos) &
         R_SCU_MIX_MVPDR_MXPDUP_Msk) |
        (((uint32_t) p_cfg->ramp_down <<
          R_SCU_MIX_MVPDR_MXPDDW_Pos) &
         R_SCU_MIX_MVPDR_MXPDDW_Msk);

    p_mix->MDBER.WORD = 0U;

    for (uint8_t input = 0U; input < SCU_MIX_INPUT_COUNT; input++)
    {
        p_mix->MDB[input].WORD =
            (uint32_t) p_cfg->gain[input] &
            R_SCU_MIX_MDB_VALUE_Msk;
    }

    p_mix->MDBER.WORD = R_SCU_MIX_MDBER_MIXDBEN_Msk;

    /* INIT stays 1 until the transfer starts. */
}

static fsp_err_t r_scu_dvc_validate(scu_dvc_cfg_t const * p_cfg)
{
    uint32_t otbl;
    uint32_t volume;
    fsp_err_t err;

    if (!r_scu_cmd_channel_count_valid(p_cfg->channels))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((p_cfg->ramp_up > 23U) ||
        (p_cfg->ramp_down > 23U) ||
        (p_cfg->ramp_target > 0x3FFU) ||
        (p_cfg->ramp_wait > 0x00FFFFFFUL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = r_scu_cmd_bit_width_get(p_cfg->bit_width, &otbl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    for (uint8_t channel = 0U; channel < p_cfg->channels; channel++)
    {
        err = r_scu_volume_convert(p_cfg->volume_mdB[channel], &volume);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}

/* The configuration has been checked by r_scu_dvc_validate(). */
static void r_scu_dvc_configure(R_SCU_CMD_DVC_Type * p_dvc,
                                scu_dvc_cfg_t const * p_cfg,
                                uint32_t stored_volume[8])
{
    uint32_t otbl = 0U;
    uint32_t volume[SCU_AUDIO_CHANNEL_MAX];

    (void) r_scu_cmd_bit_width_get(p_cfg->bit_width, &otbl);

    for (uint8_t channel = 0U; channel < p_cfg->channels; channel++)
    {
        (void) r_scu_volume_convert(p_cfg->volume_mdB[channel],
                                    &volume[channel]);
    }

    for (uint8_t channel = p_cfg->channels;
         channel < SCU_AUDIO_CHANNEL_MAX;
         channel++)
    {
        volume[channel] = R_SCU_DVC_VOL_0DB;
    }

    p_dvc->SWRSR.WORD = 0U;
    p_dvc->SWRSR.WORD = R_SCU_SWRSR_SWRST_Msk;
    p_dvc->DVUIR.WORD = R_SCU_INIT_Msk;

    p_dvc->ADINR.WORD =
        ((otbl << R_SCU_ADINR_OTBL_Pos) &
         R_SCU_ADINR_OTBL_Msk) |
        ((uint32_t) p_cfg->channels &
         R_SCU_ADINR_CHNUM_Msk);

    p_dvc->DVUER.WORD = 0U;

    p_dvc->DVUCR.WORD =
        (p_cfg->digital_volume_enable ?
         R_SCU_DVC_DVUCR_VVMD_Msk : 0U) |
        (p_cfg->volume_ramp_enable ?
         R_SCU_DVC_DVUCR_VRMD_Msk : 0U) |
        (p_cfg->zero_cross_enable ?
         R_SCU_DVC_DVUCR_ZCMD_Msk : 0U);

    p_dvc->ZCMCR.WORD =
        (uint32_t) p_cfg->zero_cross_channel_mask;

    /*
     * VRCTR[7:0] must be 0xFF when VRMD = 1.
     */
    p_dvc->VRCTR.WORD =
        p_cfg->volume_ramp_enable ?
        R_SCU_DVC_CHANNEL_ALL_Msk :
        (uint32_t) p_cfg->ramp_channel_mask;

    p_dvc->VRPDR.WORD =
        (((uint32_t) p_cfg->ramp_up <<
          R_SCU_DVC_VRPDR_VRPDUP_Pos) &
         R_SCU_DVC_VRPDR_VRPDUP_Msk) |
        (((uint32_t) p_cfg->ramp_down <<
          R_SCU_DVC_VRPDR_VRPDDW_Pos) &
         R_SCU_DVC_VRPDR_VRPDDW_Msk);

    p_dvc->VRDBR.WORD =
        (uint32_t) p_cfg->ramp_target &
        R_SCU_DVC_VRDBR_VRDB_Msk;

    p_dvc->VRWTR.WORD =
        p_cfg->ramp_wait &
        R_SCU_DVC_VRWTR_VRWT_Msk;

    for (uint8_t channel = 0U;
         channel < SCU_AUDIO_CHANNEL_MAX;
         channel++)
    {
        p_dvc->VOL[channel].WORD =
            volume[channel] & R_SCU_DVC_VOL_VALUE_Msk;

        stored_volume[channel] = volume[channel];
    }

    p_dvc->DVUER.WORD = R_SCU_DVC_DVUER_DVCEN_Msk;

    /* INIT stays 1 until the transfer starts. */
}

static fsp_err_t r_scu_cmd_configure(scu_instance_ctrl_t * p_ctrl,
                              uint8_t cmd_id,
                              scu_cmd_cfg_t const * p_cfg)
{
    fsp_err_t err;
    uint32_t timing;
    uint32_t dalign;
    uint32_t route = 0U;

    if ((cmd_id >= SCU_CMD_CHANNEL_COUNT) ||
        (p_cfg->cmd_case > SCU_CMD_CASE_INPUT3_DVC) ||
        (p_cfg->output_shift > 15U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    for (uint8_t input = 0U; input < SCU_CTU_INPUT_COUNT; input++)
    {
        if (p_cfg->input_select[input] > 11U)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    if (p_cfg->synchronous_timing_from_src &&
        (p_cfg->synchronous_src_id >= SCU_SRC_CHANNEL_COUNT))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = r_scu_timing_value_get(&p_cfg->output_timing, &timing);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_channel_map_get(p_cfg->channel_map,
                                p_cfg->dvc.channels,
                                p_cfg->channel_map_enable,
                                false,
                                &dalign);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /*
     * SRC selected must configure sync_out=1.
     */
    if (p_cfg->synchronous_timing_from_src &&
        ((0U ==
          (p_ctrl->configured_src_mask &
           (uint16_t) (1U << p_cfg->synchronous_src_id))) ||
         (!p_ctrl->src_cfg[p_cfg->synchronous_src_id].sync_output)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /*
     * Validate the nested CTU, MIX and DVC settings before the first
     * register write, so that an error leaves the hardware untouched.
     */
    if (SCU_CMD_CASE_CTU_MIX_DVC == p_cfg->cmd_case)
    {
        for (uint8_t input = 0U; input < SCU_CTU_INPUT_COUNT; input++)
        {
            err = r_scu_ctu_validate(&p_cfg->ctu[input]);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
        }

        err = r_scu_mix_validate(&p_cfg->mix);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    err = r_scu_dvc_validate(&p_cfg->dvc);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    R_SCU_CMD_Type * p_cmd = &p_ctrl->p_reg->CMD[cmd_id];

    p_cmd->CONTROL.WORD = 0U;

    p_cmd->out_BUSIF_MODE.WORD =
        R_SCU_BUSIF_DMA_Msk |
        (((uint32_t) p_cfg->output_shift <<
          R_SCU_BUSIF_SHIFT_NUM_Pos) &
         R_SCU_BUSIF_SHIFT_NUM_Msk) |
        (p_cfg->output_shift_right ?
         R_SCU_BUSIF_SHIFT_DIR_Msk : 0U);

    p_cmd->BUSIF_DALIGN.WORD = dalign;

    route =
        (((uint32_t) p_cfg->input_select[0] << 0U)  & 0x0000000FUL) |
        (((uint32_t) p_cfg->input_select[1] << 4U)  & 0x000000F0UL) |
        (((uint32_t) p_cfg->input_select[2] << 8U)  & 0x00000F00UL) |
        (((uint32_t) p_cfg->input_select[3] << 12U) & 0x0000F000UL) |
        (((uint32_t) p_cfg->cmd_case <<
          R_SCU_CMD_ROUTE_CASE_Pos) &
         R_SCU_CMD_ROUTE_CASE_Msk);

    if (p_cfg->synchronous_timing_from_src)
    {
        route |=
            R_SCU_CMD_ROUTE_SYNCO_EN_Msk |
            (((uint32_t) p_cfg->synchronous_src_id <<
              R_SCU_CMD_ROUTE_SYNCO_SRC_Pos) &
             R_SCU_CMD_ROUTE_SYNCO_SRC_Msk);
    }

    p_cmd->ROUTE_SELECT.WORD = route;
    p_cmd->OUT_TIMSEL.WORD   = timing;

    if (SCU_CMD_CASE_CTU_MIX_DVC == p_cfg->cmd_case)
    {
        for (uint8_t input = 0U;
             input < SCU_CTU_INPUT_COUNT;
             input++)
        {
            r_scu_ctu_configure(&p_cmd->CTU[input], &p_cfg->ctu[input]);
        }

        r_scu_mix_configure(&p_cmd->MIX, &p_cfg->mix);

        p_ctrl->mix_initialized[cmd_id] = true;
    }
    else
    {
        p_ctrl->mix_initialized[cmd_id] = false;
    }

    r_scu_dvc_configure(&p_cmd->DVC,
                        &p_cfg->dvc,
                        p_ctrl->dvc_volume[cmd_id]);

    p_ctrl->dvc_initialized[cmd_id] = true;
    p_ctrl->dvc_muted[cmd_id]       = false;
    p_ctrl->cmd_cfg[cmd_id]         = *p_cfg;

    p_ctrl->configured_cmd_mask |= (uint8_t) (1U << cmd_id);

    /*
     * Recompute from all configured CMDs so that a reconfiguration does
     * not leave stale SRC bits and unused inputs are not counted.
     */
    r_scu_cmd_route_mask_rebuild(p_ctrl);

    return FSP_SUCCESS;
}

static void r_scu_cmd_route_mask_rebuild(scu_instance_ctrl_t * p_ctrl)
{
    uint16_t mask = 0U;

    for (uint8_t cmd = 0U; cmd < SCU_CMD_CHANNEL_COUNT; cmd++)
    {
        if (0U == (p_ctrl->configured_cmd_mask & (1U << cmd)))
        {
            continue;
        }

        for (uint8_t input = 0U; input < SCU_CTU_INPUT_COUNT; input++)
        {
            uint8_t const selection =
                p_ctrl->cmd_cfg[cmd].input_select[input];

            if (r_scu_cmd_input_used(&p_ctrl->cmd_cfg[cmd], input) &&
                (selection < SCU_SRC_CHANNEL_COUNT))
            {
                mask |= (uint16_t) (1U << selection);
            }
        }
    }

    p_ctrl->src_consumed_by_cmd_mask = mask;
}

static fsp_err_t r_scu_cmd_volume_set(scu_instance_ctrl_t * p_ctrl,
                               uint8_t dvc_id,
                               int32_t left_mdB,
                               int32_t right_mdB)
{
    fsp_err_t err;
    uint32_t left;
    uint32_t right;

    if (dvc_id >= SCU_CMD_CHANNEL_COUNT)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (!p_ctrl->dvc_initialized[dvc_id])
    {
        return FSP_ERR_NOT_OPEN;
    }

    err = r_scu_volume_convert(left_mdB, &left);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_volume_convert(right_mdB, &right);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    R_SCU_CMD_DVC_Type * p_dvc =
        &p_ctrl->p_reg->CMD[dvc_id].DVC;

    p_dvc->DVUER.WORD = 0U;

    p_dvc->VOL[0].WORD =
        left & R_SCU_DVC_VOL_VALUE_Msk;

    p_dvc->VOL[1].WORD =
        right & R_SCU_DVC_VOL_VALUE_Msk;

    /*
     * Preserve VRMD and ZCMD, turn on only VVMD.
     */
    p_dvc->DVUCR.WORD |= R_SCU_DVC_DVUCR_VVMD_Msk;

    p_dvc->DVUER.WORD = R_SCU_DVC_DVUER_DVCEN_Msk;

    p_ctrl->dvc_volume[dvc_id][0] = left;
    p_ctrl->dvc_volume[dvc_id][1] = right;

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_cmd_mute_set(scu_instance_ctrl_t * p_ctrl,
                             uint8_t               dvc_id,
                             bool                  mute)
{
    R_SCU_CMD_DVC_Type * p_dvc;
    uint8_t channels;
    uint32_t channel_mask;
    uint32_t dvucr;

    if (dvc_id >= SCU_CMD_CHANNEL_COUNT)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (!p_ctrl->dvc_initialized[dvc_id])
    {
        return FSP_ERR_NOT_OPEN;
    }

    channels = p_ctrl->cmd_cfg[dvc_id].dvc.channels;

    if ((0U == channels) ||
        (channels > SCU_AUDIO_CHANNEL_MAX))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    channel_mask = (SCU_AUDIO_CHANNEL_MAX == channels) ?
                   R_SCU_DVC_CHANNEL_ALL_Msk :
                   ((1UL << channels) - 1UL);

    p_dvc = &p_ctrl->p_reg->CMD[dvc_id].DVC;

    /*
     * Disable reflection of DVC parameter registers.
     */
    p_dvc->DVUER.WORD = 0U;

    dvucr = p_dvc->DVUCR.WORD;

    if (mute)
    {
        /*
         * Enable zero-cross mute mode and request mute for every
         * active channel.
         */
        dvucr |= R_SCU_DVC_DVUCR_ZCMD_Msk;
        p_dvc->ZCMCR.WORD = channel_mask;
    }
    else
    {
        /*
         * Clear zero-cross mute requests.
         *
         * ZCMD is intentionally preserved so a later mute request can
         * be applied without changing the selected DVC operating mode.
         */
        p_dvc->ZCMCR.WORD = 0U;
    }

    p_dvc->DVUCR.WORD = dvucr;

    /*
     * Reflect updated DVC parameters into processing logic.
     */
    p_dvc->DVUER.WORD =
        R_SCU_DVC_DVUER_DVCEN_Msk;

    p_ctrl->dvc_muted[dvc_id] = mute;

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_cmd_mixer_gain_set(scu_instance_ctrl_t * p_ctrl,
                                   uint8_t               cmd_id,
                                   uint8_t               input_id,
                                   int32_t               gain_mdB)
{
    R_SCU_MIX_Type * p_mix;
    uint32_t setting;

    if ((cmd_id >= SCU_CMD_CHANNEL_COUNT) ||
        (input_id >= SCU_MIX_INPUT_COUNT))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (!p_ctrl->mix_initialized[cmd_id])
    {
        return FSP_ERR_NOT_OPEN;
    }

    /* Raw 0 to 1022 are 0 dB to -127.75 dB, raw 1023 is -infinity. */
    if ((gain_mdB > 0) ||
        (gain_mdB < -127875) ||
        (0 != (gain_mdB % 125)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    setting = (uint32_t) (-gain_mdB / 125);

    p_mix = &p_ctrl->p_reg->CMD[cmd_id].MIX;

    p_mix->MDBER.WORD = 0U;

    p_mix->MDB[input_id].WORD =
        setting & R_SCU_MIX_MDB_VALUE_Msk;

    p_mix->MDBER.WORD =
        R_SCU_MIX_MDBER_MIXDBEN_Msk;

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_cmd_start(scu_instance_ctrl_t * p_ctrl,
                          uint8_t cmd_mask)
{
    for (uint8_t id = 0U; id < SCU_CMD_CHANNEL_COUNT; id++)
    {
        if (0U == (cmd_mask & (uint8_t) (1U << id)))
        {
            continue;
        }

        R_SCU_CMD_Type * p_cmd = &p_ctrl->p_reg->CMD[id];
        bool const uses_ctu_mix =
            (SCU_CMD_CASE_CTU_MIX_DVC == p_ctrl->cmd_cfg[id].cmd_case);

        /*
         * Initialize the DVC, MIX and CTU of the route for at least one system
         * clock cycle, release them, then set the start bit.
         */
        p_cmd->DVC.DVUIR.WORD = R_SCU_INIT_Msk;

        if (uses_ctu_mix)
        {
            p_cmd->MIX.MIXIR.WORD = R_SCU_INIT_Msk;

            for (uint8_t ctu = 0U; ctu < SCU_CTU_INPUT_COUNT; ctu++)
            {
                p_cmd->CTU[ctu].CTUIR.WORD = R_SCU_INIT_Msk;
            }

            for (uint8_t ctu = 0U; ctu < SCU_CTU_INPUT_COUNT; ctu++)
            {
                p_cmd->CTU[ctu].CTUIR.WORD = 0U;
            }

            p_cmd->MIX.MIXIR.WORD = 0U;
        }

        p_cmd->DVC.DVUIR.WORD = 0U;

        p_cmd->CONTROL.WORD = R_SCU_CONTROL_START_OUT_Msk;
    }

    p_ctrl->running_cmd_mask |= cmd_mask;

    return FSP_SUCCESS;
}

static void r_scu_cmd_stop(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_mask)
{
    for (uint8_t id = 0U; id < SCU_CMD_CHANNEL_COUNT; id++)
    {
        if (0U != (cmd_mask & (uint8_t) (1U << id)))
        {
            R_SCU_CMD_Type * p_cmd = &p_ctrl->p_reg->CMD[id];

            /*
             * Clear the start bit, then set INIT of the DVC, MIX and CTU.
             */
            p_cmd->CONTROL.WORD   = 0U;
            p_cmd->DVC.DVUIR.WORD = R_SCU_INIT_Msk;
            p_cmd->MIX.MIXIR.WORD = R_SCU_INIT_Msk;

            for (uint8_t ctu = 0U; ctu < SCU_CTU_INPUT_COUNT; ctu++)
            {
                p_cmd->CTU[ctu].CTUIR.WORD = R_SCU_INIT_Msk;
            }
        }
    }

    p_ctrl->running_cmd_mask &= (uint8_t) ~cmd_mask;
}

static void r_scu_cmd_reset(scu_instance_ctrl_t * p_ctrl, uint8_t cmd_mask)
{
    for (uint8_t id = 0U; id < SCU_CMD_CHANNEL_COUNT; id++)
    {
        uint8_t const bit = (uint8_t) (1U << id);

        if (0U == (cmd_mask & bit))
        {
            continue;
        }

        R_SCU_CMD_Type * p_cmd = &p_ctrl->p_reg->CMD[id];

        p_cmd->CONTROL.WORD = 0U;

        for (uint8_t ctu = 0U; ctu < SCU_CTU_INPUT_COUNT; ctu++)
        {
            p_cmd->CTU[ctu].SWRSR.WORD = 0U;
        }

        p_cmd->MIX.SWRSR.WORD = 0U;
        p_cmd->DVC.SWRSR.WORD = 0U;

        for (uint8_t ctu = 0U; ctu < SCU_CTU_INPUT_COUNT; ctu++)
        {
            p_cmd->CTU[ctu].SWRSR.WORD =
                R_SCU_SWRSR_SWRST_Msk;
        }

        p_cmd->MIX.SWRSR.WORD =
            R_SCU_SWRSR_SWRST_Msk;

        p_cmd->DVC.SWRSR.WORD =
            R_SCU_SWRSR_SWRST_Msk;

        p_ctrl->mix_initialized[id] = false;
        p_ctrl->dvc_initialized[id] = false;
        p_ctrl->dvc_muted[id]       = false;

        p_ctrl->configured_cmd_mask &= (uint8_t) ~bit;
    }

    r_scu_cmd_route_mask_rebuild(p_ctrl);
}

/*
 * Request selectors that PDMACHCR accepts:
 *   SSI BUSIFs     H'00..H'15, H'39..H'56 (source and destination)
 *   SRC out/in     H'2D..H'36             (SRS: out, DRS: in)
 *   CMD out        H'37..H'38             (source only)
 */
#define SCU_DMACPP_SRS_VALID(req) \
    (((uint32_t) (req) <= 0x15UL) || \
     (((uint32_t) (req) >= 0x2DUL) && ((uint32_t) (req) <= 0x56UL)))

#define SCU_DMACPP_DRS_VALID(req) \
    (((uint32_t) (req) <= 0x15UL) || \
     (((uint32_t) (req) >= 0x2DUL) && ((uint32_t) (req) <= 0x36UL)) || \
     (((uint32_t) (req) >= 0x39UL) && ((uint32_t) (req) <= 0x56UL)))

static bool r_scu_dmacpp_duplicate_exists(
    scu_instance_ctrl_t * p_ctrl,
    uint8_t instance,
    scu_dmacpp_link_cfg_t const * p_cfg)
{
    uint32_t prepared = p_ctrl->prepared_dmacpp_mask[instance];

    for (uint8_t channel = 0U;
         channel < SCU_DMACPP_LINK_COUNT;
         channel++)
    {
        if ((channel == p_cfg->channel) ||
            (0U == (prepared & (1UL << channel))))
        {
            continue;
        }

        scu_dmacpp_link_cfg_t const * p_other =
            &p_ctrl->dmacpp_cfg[instance][channel];

        if ((p_other->source_address ==
             p_cfg->source_address) ||
            (p_other->destination_address ==
             p_cfg->destination_address) ||
            (p_other->source_request ==
             p_cfg->source_request) ||
            (p_other->destination_request ==
             p_cfg->destination_request))
        {
            return true;
        }
    }

    return false;
}

static fsp_err_t r_scu_dmacpp_configure(
    scu_instance_ctrl_t * p_ctrl,
    scu_dmacpp_link_cfg_t const * p_cfg)
{
    if ((p_cfg->instance >= SCU_DMACPP_INSTANCE_COUNT) ||
        (p_cfg->channel >= R_AUDIO_DMACPP_CHANNEL_COUNT))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /*
     * Only the request selectors listed at SCU_DMACPP_SRS_VALID and
     * SCU_DMACPP_DRS_VALID are allowed (H'00 is valid: SSI[i]_[0]_[0]_BUSIFp).
     */
    if (!SCU_DMACPP_SRS_VALID(p_cfg->source_request) ||
        !SCU_DMACPP_DRS_VALID(p_cfg->destination_request))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if ((0U != (p_cfg->source_address & 0x3U)) ||
        (0U != (p_cfg->destination_address & 0x3U)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    R_AUDIO_DMACPP_Type * p_dmacpp =
        p_ctrl->p_dmacpp[p_cfg->instance];

    if (NULL == p_dmacpp)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    R_AUDIO_DMACPP_Channel_Type * p_channel =
        &p_dmacpp->CHANNEL[p_cfg->channel];

    if (0U != p_channel->PDMACHCR.b.DE)
    {
        return FSP_ERR_IN_USE;
    }

    /*
     * The same source address, destination address, source request or
     * destination request must not be set in another channel.
     */
    if (r_scu_dmacpp_duplicate_exists(p_ctrl,
                                      p_cfg->instance,
                                      p_cfg))
    {
        return FSP_ERR_IN_USE;
    }

    p_channel->PDMASAR = p_cfg->source_address;
    p_channel->PDMADAR = p_cfg->destination_address;

    R_AUDIO_DMACPP_PDMACHCR_Type chcr;

    chcr.WORD  = 0U;
    chcr.b.SRS = p_cfg->source_request;
    chcr.b.DRS = p_cfg->destination_request;
    chcr.b.DE  = 0U;

    p_channel->PDMACHCR.WORD = chcr.WORD;

    p_ctrl->dmacpp_cfg[p_cfg->instance][p_cfg->channel] = *p_cfg;

    p_ctrl->prepared_dmacpp_mask[p_cfg->instance] |=
        (1UL << p_cfg->channel);

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_dmacpp_start(
    scu_instance_ctrl_t * p_ctrl,
    scu_resource_set_t const * p_resources)
{
    /*
     * Check every requested channel before enabling any of them, so
     * that a failure does not leave some channels running.
     */
    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        uint32_t const mask =
            p_resources->dmacpp_mask[instance];

        if (0U == mask)
        {
            continue;
        }

        R_AUDIO_DMACPP_Type * p_dmacpp =
            p_ctrl->p_dmacpp[instance];

        if (NULL == p_dmacpp)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        for (uint8_t channel = 0U;
             channel < R_AUDIO_DMACPP_CHANNEL_COUNT;
             channel++)
        {
            if ((0U != (mask & (1UL << channel))) &&
                (0U != p_dmacpp->CHANNEL[channel].PDMACHCR.b.DE))
            {
                return FSP_ERR_IN_USE;
            }
        }
    }

    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        uint32_t const mask =
            p_resources->dmacpp_mask[instance];

        if (0U == mask)
        {
            continue;
        }

        R_AUDIO_DMACPP_Type * p_dmacpp =
            p_ctrl->p_dmacpp[instance];

        for (uint8_t channel = 0U;
             channel < R_AUDIO_DMACPP_CHANNEL_COUNT;
             channel++)
        {
            uint32_t const bit = 1UL << channel;

            if (0U == (mask & bit))
            {
                continue;
            }

            /*
             * Set DE, keep SRS/DRS.
             */
            p_dmacpp->CHANNEL[channel].PDMACHCR.b.DE = 1U;

            p_ctrl->running_dmacpp_mask[instance] |= bit;
        }
    }

    return FSP_SUCCESS;
}

static fsp_err_t r_scu_dmacpp_stop(
    scu_instance_ctrl_t * p_ctrl,
    scu_resource_set_t const * p_resources)
{
    fsp_err_t result = FSP_SUCCESS;

    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        uint32_t const mask =
            p_resources->dmacpp_mask[instance];

        if (0U == mask)
        {
            continue;
        }

        R_AUDIO_DMACPP_Type * p_dmacpp =
            p_ctrl->p_dmacpp[instance];

        if (NULL == p_dmacpp)
        {
            result = FSP_ERR_INVALID_ARGUMENT;
            continue;
        }

        for (uint8_t channel = 0U;
             channel < R_AUDIO_DMACPP_CHANNEL_COUNT;
             channel++)
        {
            uint32_t const bit = 1UL << channel;

            if (0U == (mask & bit))
            {
                continue;
            }

            R_AUDIO_DMACPP_Channel_Type * p_ch =
                &p_dmacpp->CHANNEL[channel];

            /*
             * Clear DE only. SRS and DRS stay unchanged.
             */
            p_ch->PDMACHCR.b.DE = 0U;

            uint32_t timeout =
                p_ctrl->p_cfg->dmacpp_stop_timeout;

            while (0U != p_ch->PDMACHCR.b.DE)
            {
                if (0U == timeout)
                {
                    result = FSP_ERR_TIMEOUT;
                    break;
                }

                R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);
                timeout--;
            }

            if (0U == p_ch->PDMACHCR.b.DE)
            {
                p_ctrl->running_dmacpp_mask[instance] &= ~bit;
            }
        }
    }

    return result;
}

static void r_scu_dmacpp_reset(
    scu_instance_ctrl_t * p_ctrl,
    scu_resource_set_t const * p_resources)
{
    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        uint32_t const mask =
            p_resources->dmacpp_mask[instance];

        if ((0U == mask) || (NULL == p_ctrl->p_dmacpp[instance]))
        {
            continue;
        }

        for (uint8_t channel = 0U;
             channel < R_AUDIO_DMACPP_CHANNEL_COUNT;
             channel++)
        {
            uint32_t const bit = 1UL << channel;

            if (0U == (mask & bit))
            {
                continue;
            }

            R_AUDIO_DMACPP_Channel_Type * p_ch =
                &p_ctrl->p_dmacpp[instance]->CHANNEL[channel];

            p_ch->PDMASAR       = 0U;
            p_ch->PDMADAR       = 0U;
            p_ch->PDMACHCR.WORD = 0U;

            p_ctrl->prepared_dmacpp_mask[instance] &= ~bit;

            if (channel < SCU_DMACPP_LINK_COUNT)
            {
                memset(&p_ctrl->dmacpp_cfg[instance][channel],
                       0,
                       sizeof(p_ctrl->dmacpp_cfg[instance][channel]));
            }
        }
    }
}

/** SCU implementation of the SCU interface (@ref SCU_API). */
const scu_api_t g_scu_on_scu =
{
    .open             = R_SCU_Open,
    .close            = R_SCU_Close,
    .srcConfigure     = R_SCU_SrcConfigure,
    .cmdConfigure     = R_SCU_CmdConfigure,
    .dmacppConfigure  = R_SCU_DmacppConfigure,
    .prepare          = R_SCU_Prepare,
    .start            = R_SCU_Start,
    .stop             = R_SCU_Stop,
    .reset            = R_SCU_Reset,
    .volumeSet        = R_SCU_VolumeSet,
    .muteSet          = R_SCU_MuteSet,
    .mixerGainSet     = R_SCU_MixerGainSet,
    .statusGet        = R_SCU_StatusGet,
    .errorsClear      = R_SCU_ErrorsClear,
    .eventMaskSet     = R_SCU_EventMaskSet,
    .callbackSet      = R_SCU_CallbackSet,
};

#if SCU_CFG_PARAM_CHECKING_ENABLE

static fsp_err_t r_scu_open_param_checking(scu_instance_ctrl_t * p_ctrl,
                                           scu_cfg_t const * p_cfg)
{
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);

    FSP_ERROR_RETURN(SCU_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(p_cfg->unit < SCU_UNIT_COUNT,
                     FSP_ERR_IP_CHANNEL_NOT_PRESENT);

    return FSP_SUCCESS;
}

#endif

static void r_scu_register_pointers_set(scu_instance_ctrl_t * p_ctrl,
                                        uint8_t unit)
{
    if (0U == unit)
    {
        p_ctrl->p_reg     = R_SCU0;
        p_ctrl->pdma_base = R_SCU_PDMA0_BASE;

        p_ctrl->p_dmacpp[0] = R_SCU_DMACPP_SLOT(0U, 0U);
        p_ctrl->p_dmacpp[1] = R_SCU_DMACPP_SLOT(0U, 1U);
        p_ctrl->p_dmacpp[2] = R_SCU_DMACPP_SLOT(0U, 2U);
    }
    else
    {
        p_ctrl->p_reg     = R_SCU1;
        p_ctrl->pdma_base = R_SCU_PDMA1_BASE;

        p_ctrl->p_dmacpp[0] = R_SCU_DMACPP_SLOT(1U, 0U);
        p_ctrl->p_dmacpp[1] = R_SCU_DMACPP_SLOT(1U, 1U);
        p_ctrl->p_dmacpp[2] = R_SCU_DMACPP_SLOT(1U, 2U);
    }
}

/*******************************************************************************************************************//**
 * @addtogroup SCU
 * @{
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open the SCU unit and initialize the control block.
 * Implements @ref scu_api_t::open.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Open(scu_ctrl_t * const p_api_ctrl,
                     scu_cfg_t const * const p_cfg)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_scu_open_param_checking(p_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif
    memset(p_ctrl, 0, sizeof(*p_ctrl));

    p_ctrl->p_cfg = p_cfg;
    r_scu_register_pointers_set(p_ctrl, p_cfg->unit);

    p_ctrl->p_callback = p_cfg->p_callback;
    p_ctrl->p_context  = p_cfg->p_context;
    p_ctrl->open       = SCU_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop all running SCU resources and close the control block.
 * Implements @ref scu_api_t::close.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Close(scu_ctrl_t * const p_api_ctrl)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    scu_resource_set_t resources =
    {
        .src_mask = p_ctrl->running_src_mask,
        .cmd_mask = p_ctrl->running_cmd_mask,
        .dmacpp_mask =
        {
            p_ctrl->running_dmacpp_mask[0],
            p_ctrl->running_dmacpp_mask[1],
            p_ctrl->running_dmacpp_mask[2],
        },
    };

    fsp_err_t err = R_SCU_Stop(p_api_ctrl, &resources);

    (void) R_SCU_EventMaskSet(p_api_ctrl, 0U);

    /*
     * Stay open if a channel did not stop, so the caller can retry
     * R_SCU_Close() or R_SCU_Stop().
     */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configure one SRC (sampling rate converter) instance.
 * Implements @ref scu_api_t::srcConfigure.
 **********************************************************************************************************************/
fsp_err_t R_SCU_SrcConfigure(scu_ctrl_t * const p_api_ctrl,
                             uint8_t src_id,
                             scu_src_cfg_t const * const p_cfg)
{
    scu_instance_ctrl_t * p_ctrl = (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(src_id < SCU_SRC_CHANNEL_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    FSP_ERROR_RETURN(0U == (p_ctrl->running_src_mask & (1U << src_id)),
                     FSP_ERR_IN_USE);

    return r_scu_src_configure(p_ctrl, src_id, p_cfg);
}

/*******************************************************************************************************************//**
 * Configure one CMD (CTU, MIX and DVC) instance.
 * Implements @ref scu_api_t::cmdConfigure.
 **********************************************************************************************************************/
fsp_err_t R_SCU_CmdConfigure(scu_ctrl_t * const p_api_ctrl,
                             uint8_t cmd_id,
                             scu_cmd_cfg_t const * const p_cfg)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(cmd_id < SCU_CMD_CHANNEL_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    FSP_ERROR_RETURN(
        0U == (p_ctrl->running_cmd_mask & (1U << cmd_id)),
        FSP_ERR_IN_USE);

    return r_scu_cmd_configure(p_ctrl, cmd_id, p_cfg);
}

/*******************************************************************************************************************//**
 * Configure one Audio-DMACpp channel linking the SCU and the SSIU.
 * Implements @ref scu_api_t::dmacppConfigure.
 **********************************************************************************************************************/
fsp_err_t R_SCU_DmacppConfigure(
    scu_ctrl_t * const p_api_ctrl,
    scu_dmacpp_link_cfg_t const * const p_cfg)
{
    scu_instance_ctrl_t * p_ctrl = (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    return r_scu_dmacpp_configure(p_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * Check that a resource set is configured and not running, so that it can be started.
 * Implements @ref scu_api_t::prepare.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Prepare(scu_ctrl_t * const p_api_ctrl,
                        scu_resource_set_t const * const p_resources)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(r_scu_resources_valid(p_resources),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    FSP_ERROR_RETURN(
        p_resources->src_mask ==
        (p_resources->src_mask & p_ctrl->configured_src_mask),
        FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN(
        p_resources->cmd_mask ==
        (p_resources->cmd_mask & p_ctrl->configured_cmd_mask),
        FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN(
        0U == (p_resources->src_mask & p_ctrl->running_src_mask),
        FSP_ERR_IN_USE);

    FSP_ERROR_RETURN(
        0U == (p_resources->cmd_mask & p_ctrl->running_cmd_mask),
        FSP_ERR_IN_USE);

    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        uint32_t requested =
            p_resources->dmacpp_mask[instance];

        FSP_ERROR_RETURN(
            requested ==
            (requested &
             p_ctrl->prepared_dmacpp_mask[instance]),
            FSP_ERR_NOT_OPEN);

        FSP_ERROR_RETURN(
            0U ==
            (requested &
             p_ctrl->running_dmacpp_mask[instance]),
            FSP_ERR_IN_USE);
    }

    for (uint8_t cmd = 0U; cmd < SCU_CMD_CHANNEL_COUNT; cmd++)
    {
        if (0U == (p_resources->cmd_mask & (1U << cmd)))
        {
            continue;
        }

        if (p_ctrl->cmd_cfg[cmd].synchronous_timing_from_src)
        {
            uint8_t const sync_src_id = p_ctrl->cmd_cfg[cmd].synchronous_src_id;
            uint16_t const sync_bit   = (uint16_t) (1U << sync_src_id);

            FSP_ERROR_RETURN(
                0U != (sync_bit & p_ctrl->configured_src_mask &
                    (p_resources->src_mask | p_ctrl->running_src_mask)),
                FSP_ERR_INVALID_ARGUMENT);

            /* The SRC may have been reconfigured after the CMD was configured. */
            FSP_ERROR_RETURN(p_ctrl->src_cfg[sync_src_id].sync_output,
                            FSP_ERR_INVALID_ARGUMENT);
        }

        for (uint8_t input = 0U;
             input < SCU_CTU_INPUT_COUNT;
             input++)
        {
            uint8_t src =
                p_ctrl->cmd_cfg[cmd].input_select[input];

            if (r_scu_cmd_input_used(&p_ctrl->cmd_cfg[cmd], input) &&
                (src < SCU_SRC_CHANNEL_COUNT))
            {
                FSP_ERROR_RETURN(
                    0U !=
                    (p_resources->src_mask &
                     (uint16_t) (1U << src)),
                    FSP_ERR_INVALID_ARGUMENT);

                /*
                 * With sync_out set in synchronous mode, the SRC output must
                 * go directly to memory and must not be routed through CMD.
                 */
                FSP_ERROR_RETURN(
                    !((SCU_SRC_MODE_SYNCHRONOUS ==
                       p_ctrl->src_cfg[src].mode) &&
                      p_ctrl->src_cfg[src].sync_output),
                    FSP_ERR_INVALID_ARGUMENT);
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start the Audio-DMACpp channels, SRC and CMD instances of a resource set.
 * Implements @ref scu_api_t::start.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Start(scu_ctrl_t * const p_api_ctrl,
                      scu_resource_set_t const * const p_resources)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

    fsp_err_t err;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(r_scu_resources_valid(p_resources),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    err = R_SCU_Prepare(p_api_ctrl, p_resources);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /*
     * Input/output timing must be stable before the SCU starts.
     */

    err = r_scu_dmacpp_start(p_ctrl, p_resources);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_scu_cmd_start(p_ctrl, p_resources->cmd_mask);

    if (FSP_SUCCESS != err)
    {
        (void) r_scu_dmacpp_stop(p_ctrl, p_resources);
        return err;
    }

    err = r_scu_src_start(p_ctrl, p_resources->src_mask);

    if (FSP_SUCCESS != err)
    {
        r_scu_cmd_stop(p_ctrl, p_resources->cmd_mask);
        (void) r_scu_dmacpp_stop(p_ctrl, p_resources);
        return err;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the resources of a resource set.
 * Implements @ref scu_api_t::stop.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Stop(scu_ctrl_t * const p_api_ctrl,
                     scu_resource_set_t const * const p_resources)
{
    scu_instance_ctrl_t * p_ctrl = (scu_instance_ctrl_t *) p_api_ctrl;
    fsp_err_t err;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(r_scu_resources_valid(p_resources),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Stop close to output destination first. */
    r_scu_cmd_stop(p_ctrl, p_resources->cmd_mask);
    r_scu_src_stop(p_ctrl, p_resources->src_mask);

    err = r_scu_dmacpp_stop(p_ctrl, p_resources);

    return err;
}

/*******************************************************************************************************************//**
 * Reset the resources of a resource set. The resources must be stopped.
 * Implements @ref scu_api_t::reset.
 **********************************************************************************************************************/
fsp_err_t R_SCU_Reset(scu_ctrl_t * const p_api_ctrl,
                      scu_resource_set_t const * const p_resources)
{
    scu_instance_ctrl_t * p_ctrl = (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(r_scu_resources_valid(p_resources),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    if ((0U != (p_ctrl->running_src_mask & p_resources->src_mask)) ||
        (0U != (p_ctrl->running_cmd_mask & p_resources->cmd_mask)))
    {
        return FSP_ERR_IN_USE;
    }

    for (uint32_t i = 0; i < SCU_DMACPP_INSTANCE_COUNT; i++)
    {
        if (0U !=
            (p_ctrl->running_dmacpp_mask[i] &
             p_resources->dmacpp_mask[i]))
        {
            return FSP_ERR_IN_USE;
        }
    }

    r_scu_src_reset(p_ctrl, p_resources->src_mask);
    r_scu_cmd_reset(p_ctrl, p_resources->cmd_mask);
    r_scu_dmacpp_reset(p_ctrl, p_resources);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the DVC volume of a CMD instance.
 * Implements @ref scu_api_t::volumeSet.
 **********************************************************************************************************************/
fsp_err_t R_SCU_VolumeSet(scu_ctrl_t * const p_api_ctrl,
                          uint8_t            dvc_id,
                          int32_t            left_mdB,
                          int32_t            right_mdB)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);

    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open,
                     FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(dvc_id < SCU_CMD_CHANNEL_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(
        0U !=
        (p_ctrl->configured_cmd_mask &
         (uint8_t) (1U << dvc_id)),
        FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN(p_ctrl->dvc_initialized[dvc_id],
                     FSP_ERR_NOT_OPEN);

    return r_scu_cmd_volume_set(p_ctrl,
                                dvc_id,
                                left_mdB,
                                right_mdB);
}

/*******************************************************************************************************************//**
 * Mute or unmute the DVC of a CMD instance.
 * Implements @ref scu_api_t::muteSet.
 **********************************************************************************************************************/
fsp_err_t R_SCU_MuteSet(scu_ctrl_t * const p_api_ctrl,
                        uint8_t            dvc_id,
                        bool               mute)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);

    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open,
                     FSP_ERR_NOT_OPEN);
#endif

    FSP_ERROR_RETURN(dvc_id < SCU_CMD_CHANNEL_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(
        0U !=
        (p_ctrl->configured_cmd_mask &
         (uint8_t) (1U << dvc_id)),
        FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN(p_ctrl->dvc_initialized[dvc_id],
                     FSP_ERR_NOT_OPEN);

    return r_scu_cmd_mute_set(p_ctrl, dvc_id, mute);
}

/*******************************************************************************************************************//**
 * Set the gain of one MIX input of a CMD instance.
 * Implements @ref scu_api_t::mixerGainSet.
 **********************************************************************************************************************/
fsp_err_t R_SCU_MixerGainSet(scu_ctrl_t * const p_api_ctrl,
                             uint8_t            cmd_id,
                             uint8_t            input_id,
                             int32_t            gain_mdB)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);

    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open,
                     FSP_ERR_NOT_OPEN);
#endif

    FSP_ERROR_RETURN(cmd_id < SCU_CMD_CHANNEL_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(input_id < SCU_MIX_INPUT_COUNT,
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(
        0U !=
        (p_ctrl->configured_cmd_mask &
         (uint8_t) (1U << cmd_id)),
        FSP_ERR_NOT_OPEN);

    /*
     * MIX only operate with cmd_case = CTU -> MIX -> DVC.
     */
    FSP_ERROR_RETURN(
        SCU_CMD_CASE_CTU_MIX_DVC ==
        p_ctrl->cmd_cfg[cmd_id].cmd_case,
        FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(p_ctrl->mix_initialized[cmd_id],
                     FSP_ERR_NOT_OPEN);

    return r_scu_cmd_mixer_gain_set(p_ctrl,
                                    cmd_id,
                                    input_id,
                                    gain_mdB);
}

/*******************************************************************************************************************//**
 * Get the current SCU status.
 * Implements @ref scu_api_t::statusGet.
 **********************************************************************************************************************/
fsp_err_t R_SCU_StatusGet(scu_ctrl_t * const p_api_ctrl,
                          scu_status_t * const p_status)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

    scu_status_t status = {0};

    if ((NULL == p_ctrl) || (NULL == p_status))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open,
                     FSP_ERR_NOT_OPEN);
#else
    if (SCU_OPEN != p_ctrl->open)
    {
        return FSP_ERR_NOT_OPEN;
    }
#endif

    if (NULL == p_ctrl->p_reg)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /*
     * Read SRC hardware status.
     */
    for (uint8_t src_id = 0U;
         src_id < SCU_SRC_CHANNEL_COUNT;
         src_id++)
    {
        R_SCU_SRC_Type * p_src =
            &p_ctrl->p_reg->SRC[src_id];

        uint16_t const src_bit =
            (uint16_t) (1U << src_id);

        /*
         * Read each volatile register once so all decoding below is
         * based on the same sampled register value.
         */
        uint32_t const control =
            p_src->CONTROL.WORD;

        uint32_t const status0 =
            p_src->STATUS0.WORD &
            R_SCU_SRC_STATUS0_VALID_Msk;

        uint32_t const status1 =
            p_src->STATUS1.WORD &
            R_SCU_SRC_STATUS1_VALID_Msk;

        uint32_t const dvc_status =
            p_src->DVC.DVUSR.WORD &
            R_SCU_DVC_DVUSR_VALID_Msk;

        /*
         * Preserve raw hardware status values for the caller.
         */
        status.src_status0[src_id] = status0;
        status.src_status1[src_id] = status1;
        status.src_dvc_status[src_id] = dvc_status;

        /*
         * Decode current SRC start control state.
         */
        if (0U !=
            (control & R_SCU_CONTROL_START_IN_Msk))
        {
            status.src_start_in_mask |= src_bit;
        }

        if (0U !=
            (control & R_SCU_CONTROL_START_OUT_Msk))
        {
            status.src_start_out_mask |= src_bit;
        }

        /*
         * Decode SRC STATUS0:
         *
         * bit 16: output buffer overflow
         * bit  0: input buffer underflow
         */
        if (0U !=
            (status0 &
             R_SCU_SRC_STATUS0_OUTPUT_OF_Msk))
        {
            status.src_out_overflow_mask |= src_bit;
        }

        if (0U !=
            (status0 &
             R_SCU_SRC_STATUS0_INPUT_UF_Msk))
        {
            status.src_in_underflow_mask |= src_bit;
        }

        /*
         * Decode SRC STATUS1:
         *
         * bit 16: input buffer overflow
         * bit  0: output buffer underflow
         */
        if (0U !=
            (status1 &
             R_SCU_SRC_STATUS1_INPUT_OF_Msk))
        {
            status.src_in_overflow_mask |= src_bit;
        }

        if (0U !=
            (status1 &
             R_SCU_SRC_STATUS1_OUTPUT_UF_Msk))
        {
            status.src_out_underflow_mask |= src_bit;
        }

    }

    /*
     * Read CMD, CMD-DVC and MIX hardware status.
     */
    for (uint8_t cmd_id = 0U;
         cmd_id < SCU_CMD_CHANNEL_COUNT;
         cmd_id++)
    {
        R_SCU_CMD_Type * p_cmd =
            &p_ctrl->p_reg->CMD[cmd_id];

        uint8_t const cmd_bit =
            (uint8_t) (1U << cmd_id);

        uint32_t const control =
            p_cmd->CONTROL.WORD;

        uint32_t const system_status =
            p_cmd->SYSTEM_STATUS.WORD &
            R_SCU_CMD_SYSTEM_STATUS_VALID_Msk;

        uint32_t const dvc_status =
            p_cmd->DVC.DVUSR.WORD &
            R_SCU_DVC_DVUSR_VALID_Msk;

        uint32_t const mix_status =
            p_cmd->MIX.MIXSR.WORD &
            R_SCU_MIX_MIXSR_VALID_Msk;

        /*
         * Preserve raw hardware status.
         */
        status.cmd_system_status[cmd_id] =
            system_status;

        status.cmd_dvc_status[cmd_id] =
            dvc_status;

        status.mix_status[cmd_id] =
            mix_status;

        /*
         * Decode current CMD start control state.
         */
        if (0U !=
            (control &
             R_SCU_CONTROL_START_OUT_Msk))
        {
            status.cmd_start_out_mask |= cmd_bit;
        }

        /*
         * Decode CMD output overflow.
         */
        if (0U !=
            (system_status &
             R_SCU_CMD_STATUS_OUTPUT_OF_Msk))
        {
            status.cmd_out_overflow_mask |= cmd_bit;
        }

        /*
         * Decode MIX volume-ramp status:
         *
         * 0: stable
         * 1: ramp down
         * 2: ramp up
         */
        status.mix_ramp_status[cmd_id] =
            (uint8_t)
            ((mix_status &
              R_SCU_MIX_MIXSR_MRPSTS_Msk) >>
             R_SCU_MIX_MIXSR_MRPSTS_Pos);

    }

    /*
     * Audio-DMACpp has no separate read-only status register.
     * Read PDMACHCR.DE from every channel as the current hardware
     * enable/transfer-stop state.
     */
    for (uint8_t instance = 0U;
         instance < SCU_DMACPP_INSTANCE_COUNT;
         instance++)
    {
        R_AUDIO_DMACPP_Type * p_dmacpp =
            p_ctrl->p_dmacpp[instance];

        if (NULL == p_dmacpp)
        {
            continue;
        }

        for (uint8_t channel = 0U;
             channel < R_AUDIO_DMACPP_CHANNEL_COUNT;
             channel++)
        {
            if (0U != p_dmacpp->CHANNEL[channel].PDMACHCR.b.DE)
            {
                status.dmacpp_enable_mask[instance] |=
                    (1UL << channel);
            }
        }
    }

    *p_status = status;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Clear latched SCU error flags.
 * Implements @ref scu_api_t::errorsClear.
 **********************************************************************************************************************/
fsp_err_t R_SCU_ErrorsClear(scu_ctrl_t * const p_api_ctrl,
                            uint32_t           error_mask)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

    if (NULL == p_ctrl)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open,
                     FSP_ERR_NOT_OPEN);
#else
    if (SCU_OPEN != p_ctrl->open)
    {
        return FSP_ERR_NOT_OPEN;
    }
#endif

    if (NULL == p_ctrl->p_reg)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (0U != (error_mask & ~SCU_EVENT_W1C_MASK))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    for (uint8_t src_id = 0U;
         src_id < SCU_SRC_CHANNEL_COUNT;
         src_id++)
    {
        uint32_t const control =
            p_ctrl->p_reg->SRC[src_id].CONTROL.WORD;

        if (0U !=
            (control &
             (R_SCU_CONTROL_START_IN_Msk |
              R_SCU_CONTROL_START_OUT_Msk)))
        {
            return FSP_ERR_IN_USE;
        }
    }

    for (uint8_t cmd_id = 0U;
         cmd_id < SCU_CMD_CHANNEL_COUNT;
         cmd_id++)
    {
        uint32_t const control =
            p_ctrl->p_reg->CMD[cmd_id].CONTROL.WORD;

        if (0U !=
            (control &
             R_SCU_CONTROL_START_OUT_Msk))
        {
            return FSP_ERR_IN_USE;
        }
    }

    /*
     * Clear the requested SRC W1C factors.
     */
    for (uint8_t src_id = 0U;
         src_id < SCU_SRC_CHANNEL_COUNT;
         src_id++)
    {
        uint32_t status0_clear = 0U;
        uint32_t status1_clear = 0U;

        /*
         * SRC STATUS0:
         * bit 16 = SRC output overflow
         * bit  0 = SRC input underflow
         */
        if (0U !=
            (error_mask &
             SCU_EVENT_SRC_OUT_OVERFLOW))
        {
            status0_clear |=
                R_SCU_SRC_STATUS0_OUTPUT_OF_Msk;
        }

        if (0U !=
            (error_mask &
             SCU_EVENT_SRC_IN_UNDERFLOW))
        {
            status0_clear |=
                R_SCU_SRC_STATUS0_INPUT_UF_Msk;
        }

        /*
         * SRC STATUS1:
         * bit 16 = SRC input overflow
         * bit  0 = SRC output underflow
         */
        if (0U !=
            (error_mask &
             SCU_EVENT_SRC_IN_OVERFLOW))
        {
            status1_clear |=
                R_SCU_SRC_STATUS1_INPUT_OF_Msk;
        }

        if (0U !=
            (error_mask &
             SCU_EVENT_SRC_OUT_UNDERFLOW))
        {
            status1_clear |=
                R_SCU_SRC_STATUS1_OUTPUT_UF_Msk;
        }

        /*
         * STATUS0 and STATUS1 are R/WC1.
         * Writing zero has no effect; writing one clears the factor.
         */
        if (0U != status0_clear)
        {
            p_ctrl->p_reg->SRC[src_id].STATUS0.WORD =
                status0_clear;
        }

        if (0U != status1_clear)
        {
            p_ctrl->p_reg->SRC[src_id].STATUS1.WORD =
                status1_clear;
        }
    }

    /*
     * Clear the requested CMD output-overflow factors.
     */
    if (0U !=
        (error_mask &
         SCU_EVENT_CMD_OUT_OVERFLOW))
    {
        for (uint8_t cmd_id = 0U;
             cmd_id < SCU_CMD_CHANNEL_COUNT;
             cmd_id++)
        {
            p_ctrl->p_reg->CMD[cmd_id].
                SYSTEM_STATUS.WORD =
                R_SCU_CMD_STATUS_OUTPUT_OF_Msk;
        }
    }

    return FSP_SUCCESS;
}

/*
 * Return the DVC DVIER value that enables the interrupts of the DVC events in 'event_mask'.
 */
static uint32_t r_scu_dvc_interrupt_enable_get(uint32_t event_mask)
{
    uint32_t dvier = 0U;

    if (0U != (event_mask & SCU_EVENT_DVC_ZERO_CROSS))
    {
        dvier |= R_SCU_DVC_DVIER_ZERO_CROSS_Msk;
    }

    if (0U != (event_mask & SCU_EVENT_DVC_RAMP_LEVEL))
    {
        dvier |= R_SCU_DVC_DVIER_RAMP_LEVEL_Msk;
    }

    if (0U != (event_mask & SCU_EVENT_DVC_RAMP_MUTE))
    {
        dvier |= R_SCU_DVC_DVIER_RAMP_MUTE_Msk;
    }

    return dvier;
}

/*
 * Return the DVC events whose status bit is set in 'dvc_active' (DVUSR bits that are enabled in DVIER).
 */
static uint32_t r_scu_dvc_event_get(uint32_t dvc_active)
{
    uint32_t event = SCU_EVENT_NONE;

    if (0U != (dvc_active & R_SCU_DVC_DVIER_ZERO_CROSS_Msk))
    {
        event |= SCU_EVENT_DVC_ZERO_CROSS;
    }

    if (0U != (dvc_active & R_SCU_DVC_DVIER_RAMP_LEVEL_Msk))
    {
        event |= SCU_EVENT_DVC_RAMP_LEVEL;
    }

    if (0U != (dvc_active & R_SCU_DVC_DVIER_RAMP_MUTE_Msk))
    {
        event |= SCU_EVENT_DVC_RAMP_MUTE;
    }

    return event;
}

/*******************************************************************************************************************//**
 * Select the events reported through the callback.
 * Implements @ref scu_api_t::eventMaskSet.
 *
 * The DVC events (zero cross mute, volume ramp level and volume ramp mute) report a state of the DVC, which
 * cannot be cleared by software (DVUSR is read-only). Such an event is therefore reported once: after the
 * callback the interrupt of that event is disabled. Call this function again to enable it again.
 **********************************************************************************************************************/
fsp_err_t R_SCU_EventMaskSet(scu_ctrl_t * const p_api_ctrl,
                             uint32_t event_mask)
{
    scu_instance_ctrl_t * p_ctrl =
        (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (0U != (event_mask & ~SCU_EVENT_ALL_MASK))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    uint32_t const dvier = r_scu_dvc_interrupt_enable_get(event_mask);

    for (uint8_t id = 0U; id < SCU_SRC_CHANNEL_COUNT; id++)
    {
        uint32_t enable0 = 0U;
        uint32_t enable1 = 0U;

        if (0U !=
            (event_mask & SCU_EVENT_SRC_OUT_OVERFLOW))
        {
            enable0 |= R_SCU_SRC_STATUS0_OUTPUT_OF_Msk;
        }

        if (0U !=
            (event_mask & SCU_EVENT_SRC_IN_UNDERFLOW))
        {
            enable0 |= R_SCU_SRC_STATUS0_INPUT_UF_Msk;
        }

        if (0U !=
            (event_mask & SCU_EVENT_SRC_IN_OVERFLOW))
        {
            enable1 |= R_SCU_SRC_STATUS1_INPUT_OF_Msk;
        }

        if (0U !=
            (event_mask & SCU_EVENT_SRC_OUT_UNDERFLOW))
        {
            enable1 |= R_SCU_SRC_STATUS1_OUTPUT_UF_Msk;
        }

        p_ctrl->p_reg->SRC[id].INT_ENABLE0.WORD = enable0;
        p_ctrl->p_reg->SRC[id].INT_ENABLE1.WORD = enable1;

        p_ctrl->p_reg->SRC[id].DVC.DVIER.WORD = dvier;
    }

    for (uint8_t id = 0U; id < SCU_CMD_CHANNEL_COUNT; id++)
    {
        p_ctrl->p_reg->CMD[id].SYSTEM_INT_ENABLE.WORD =
            (0U !=
             (event_mask & SCU_EVENT_CMD_OUT_OVERFLOW)) ?
            R_SCU_CMD_STATUS_OUTPUT_OF_Msk : 0U;

        p_ctrl->p_reg->CMD[id].DVC.DVIER.WORD = dvier;
    }

    p_ctrl->event_mask = event_mask;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Update the user callback and its context.
 * Implements @ref scu_api_t::callbackSet.
 **********************************************************************************************************************/
fsp_err_t R_SCU_CallbackSet(
    scu_ctrl_t * const p_api_ctrl,
    scu_callback_t p_callback,
    void * const p_context,
    scu_callback_args_t * const p_callback_memory)
{
    scu_instance_ctrl_t * p_ctrl = (scu_instance_ctrl_t *) p_api_ctrl;

#if SCU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

static void r_scu_callback_call(scu_instance_ctrl_t * p_ctrl,
                                scu_interrupt_type_t type,
                                uint8_t id,
                                uint32_t event,
                                uint32_t dvc_status)
{
    if ((NULL == p_ctrl->p_callback) || (SCU_EVENT_NONE == event))
    {
        return;
    }

    scu_callback_args_t local_args;
    scu_callback_args_t saved_args;
    scu_callback_args_t * p_args = p_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        p_args = &local_args;
    }
    else
    {
        saved_args = *p_args;
    }

    p_args->p_context      = p_ctrl->p_context;
    p_args->interrupt_type = type;
    p_args->local_id       = id;
    p_args->event          = event;
    p_args->dvc_status     = dvc_status;

    p_ctrl->p_callback(p_args);

    if (NULL != p_ctrl->p_callback_memory)
    {
        *p_ctrl->p_callback_memory = saved_args;
    }
}

void r_scu_src_irq_process(scu_instance_ctrl_t * p_ctrl,
                                              uint8_t src_id)
{
    uint32_t status0;
    uint32_t status1;
    uint32_t dvc_status;
    uint32_t event = SCU_EVENT_NONE;

    if ((NULL == p_ctrl) ||
        (NULL == p_ctrl->p_reg) ||
        (src_id >= SCU_SRC_CHANNEL_COUNT))
    {
        return;
    }

    R_SCU_SRC_Type * p_src =
        &p_ctrl->p_reg->SRC[src_id];

    status0 =
        p_src->STATUS0.WORD &
        p_src->INT_ENABLE0.WORD &
        (R_SCU_SRC_STATUS0_OUTPUT_OF_Msk |
         R_SCU_SRC_STATUS0_INPUT_UF_Msk);

    status1 =
        p_src->STATUS1.WORD &
        p_src->INT_ENABLE1.WORD &
        (R_SCU_SRC_STATUS1_INPUT_OF_Msk |
         R_SCU_SRC_STATUS1_OUTPUT_UF_Msk);

    dvc_status =
        p_src->DVC.DVUSR.WORD &
        R_SCU_DVC_DVUSR_VALID_Msk;

    uint32_t const dvc_dvier =
        p_src->DVC.DVIER.WORD &
        R_SCU_DVC_DVIER_VALID_Msk;
    uint32_t const dvc_event =
        r_scu_dvc_event_get(dvc_status & dvc_dvier);

    if (0U !=
        (status0 &
         R_SCU_SRC_STATUS0_OUTPUT_OF_Msk))
    {
        event |= SCU_EVENT_SRC_OUT_OVERFLOW;
    }

    if (0U !=
        (status0 &
         R_SCU_SRC_STATUS0_INPUT_UF_Msk))
    {
        event |= SCU_EVENT_SRC_IN_UNDERFLOW;
    }

    if (0U !=
        (status1 &
         R_SCU_SRC_STATUS1_INPUT_OF_Msk))
    {
        event |= SCU_EVENT_SRC_IN_OVERFLOW;
    }

    if (0U !=
        (status1 &
         R_SCU_SRC_STATUS1_OUTPUT_UF_Msk))
    {
        event |= SCU_EVENT_SRC_OUT_UNDERFLOW;
    }

    /*
     * Clear only active W1C factors.
     */
    if (0U != status0)
    {
        p_src->STATUS0.WORD = status0;
    }

    if (0U != status1)
    {
        p_src->STATUS1.WORD = status1;
    }

    /*
     * DVUSR is read-only, so the DVC status cannot be cleared. Disable the interrupts of the DVC events that
     * are reported now; otherwise the interrupt would be raised again as soon as this handler returns.
     */
    if (SCU_EVENT_NONE != dvc_event)
    {
        event |= dvc_event;

        p_src->DVC.DVIER.WORD =
            dvc_dvier &
            ~r_scu_dvc_interrupt_enable_get(dvc_event);
    }

    event &= p_ctrl->event_mask;

    r_scu_callback_call(p_ctrl,
                        SCU_INTERRUPT_TYPE_SRC,
                        src_id,
                        event,
                        dvc_status);
}

void r_scu_cmd_irq_process(scu_instance_ctrl_t * p_ctrl,
                                              uint8_t cmd_id)
{
    uint32_t system_status;
    uint32_t dvc_status;
    uint32_t event = SCU_EVENT_NONE;

    if ((NULL == p_ctrl) ||
        (NULL == p_ctrl->p_reg) ||
        (cmd_id >= SCU_CMD_CHANNEL_COUNT))
    {
        return;
    }

    R_SCU_CMD_Type * p_cmd =
        &p_ctrl->p_reg->CMD[cmd_id];

    system_status =
        p_cmd->SYSTEM_STATUS.WORD &
        p_cmd->SYSTEM_INT_ENABLE.WORD &
        R_SCU_CMD_STATUS_OUTPUT_OF_Msk;

    dvc_status =
        p_cmd->DVC.DVUSR.WORD &
        R_SCU_DVC_DVUSR_VALID_Msk;

    uint32_t const dvc_dvier =
        p_cmd->DVC.DVIER.WORD &
        R_SCU_DVC_DVIER_VALID_Msk;
    uint32_t const dvc_event =
        r_scu_dvc_event_get(dvc_status & dvc_dvier);

    if (0U !=
        (system_status &
         R_SCU_CMD_STATUS_OUTPUT_OF_Msk))
    {
        event |= SCU_EVENT_CMD_OUT_OVERFLOW;

        /*
         * SYSTEM_STATUS is R/WC1.
         */
        p_cmd->SYSTEM_STATUS.WORD =
            R_SCU_CMD_STATUS_OUTPUT_OF_Msk;
    }

    /* See r_scu_src_irq_process(): the DVC status cannot be cleared, so the reported events are disabled. */
    if (SCU_EVENT_NONE != dvc_event)
    {
        event |= dvc_event;

        p_cmd->DVC.DVIER.WORD =
            dvc_dvier &
            ~r_scu_dvc_interrupt_enable_get(dvc_event);
    }

    event &= p_ctrl->event_mask;

    r_scu_callback_call(p_ctrl,
                        SCU_INTERRUPT_TYPE_CMD,
                        cmd_id,
                        event,
                        dvc_status);
}

/** @} (end addtogroup SCU) */
