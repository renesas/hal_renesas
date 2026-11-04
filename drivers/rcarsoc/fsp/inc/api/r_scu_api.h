/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef R_SCU_API_H
#define R_SCU_API_H

#include "bsp_api.h"

FSP_HEADER

/*******************************************************************************************************************//**
 * @ingroup RENESAS_AUDIO_INTERFACES
 * @defgroup SCU_API SCU Interface
 * @brief Interface for the R-Car Sampling Rate Converter Unit (SCU).
 *
 * @section SCU_API_SUMMARY Summary
 * The SCU interface provides sampling rate conversion (SRC), channel conversion (CTU), mixing (MIX),
 * digital volume control (DVC) and management of the Audio-DMACpp channels that transfer audio data
 * between the SCU and the SSIU.
 *
 * Implemented by:
 * - @ref SCU
 *
 * @{
 **********************************************************************************************************************/

#define SCU_UNIT_COUNT               (2U)
#define SCU_SRC_CHANNEL_COUNT        (10U)
#define SCU_CMD_CHANNEL_COUNT        (2U)
#define SCU_CTU_INPUT_COUNT          (4U)
#define SCU_AUDIO_CHANNEL_MAX        (8U)
#define SCU_MIX_INPUT_COUNT          (4U)

#define SCU_DMACPP_LINK_COUNT        (29U)

/*
 * Number of logical Audio-DMACpp slots per SCU instance.
 * Slots that do not exist must be left NULL in the control block.
 */
#define SCU_DMACPP_INSTANCE_COUNT    (3U)

#define SCU_SRC_MASK_ALL             (0x03FFU)
#define SCU_CMD_MASK_ALL             (0x03U)
#define SCU_DMACPP_MASK_ALL          (0x1FFFFFFFU)

typedef void scu_ctrl_t;

typedef enum e_scu_src_mode
{
    SCU_SRC_MODE_ASYNCHRONOUS = 0,
    SCU_SRC_MODE_SYNCHRONOUS  = 1,
} scu_src_mode_t;

typedef enum e_scu_timing_source
{
    SCU_TIMING_AUDIO_CLKA = 0x00,
    SCU_TIMING_AUDIO_CLKB = 0x01,
    SCU_TIMING_AUDIO_CLKC = 0x02,
    SCU_TIMING_BRGA       = 0x03,
    SCU_TIMING_BRGB       = 0x04,

    SCU_TIMING_SSI_WS0    = 0x06,
    SCU_TIMING_SSI_WS1    = 0x07,
    SCU_TIMING_SSI_WS2    = 0x08,
    SCU_TIMING_SSI_WS3    = 0x09,
    SCU_TIMING_SSI_WS4    = 0x0A,
    SCU_TIMING_SSI_WS5    = 0x0B,
    SCU_TIMING_SSI_WS6    = 0x0C,
    SCU_TIMING_SSI_WS7    = 0x0D,
    SCU_TIMING_SSI_WS9    = 0x0E,

    SCU_TIMING_AVB0       = 0x10,
    SCU_TIMING_AVB1       = 0x11,
    SCU_TIMING_AVB2       = 0x12,
    SCU_TIMING_AVB3       = 0x13,
    SCU_TIMING_AVB4       = 0x14,
    SCU_TIMING_AVB5       = 0x15,
    SCU_TIMING_AVB6       = 0x16,
    SCU_TIMING_AVB7       = 0x17,
} scu_timing_source_t;

typedef enum e_scu_audio_bit_width
{
    SCU_AUDIO_BIT_WIDTH_8  = 8,
    SCU_AUDIO_BIT_WIDTH_16 = 16,
    SCU_AUDIO_BIT_WIDTH_18 = 18,
    SCU_AUDIO_BIT_WIDTH_20 = 20,
    SCU_AUDIO_BIT_WIDTH_22 = 22,
    SCU_AUDIO_BIT_WIDTH_24 = 24,
} scu_audio_bit_width_t;

typedef enum e_scu_event
{
    SCU_EVENT_NONE               = 0,
    SCU_EVENT_SRC_OUT_OVERFLOW   = (1UL << 0),
    SCU_EVENT_SRC_IN_UNDERFLOW   = (1UL << 1),
    SCU_EVENT_SRC_IN_OVERFLOW    = (1UL << 2),
    SCU_EVENT_SRC_OUT_UNDERFLOW  = (1UL << 3),
    SCU_EVENT_CMD_OUT_OVERFLOW   = (1UL << 4),

    /*
     * DVC events. They report a state of the DVC (DVUSR), which cannot be cleared by software, so each event is
     * reported once and its interrupt is then disabled until the event mask is set again.
     */
    SCU_EVENT_DVC_ZERO_CROSS      = (1UL << 5),   ///< A channel with zero cross mute entered the mute state
    SCU_EVENT_DVC_RAMP_LEVEL      = (1UL << 6),   ///< The volume ramp reached the level of VRDBR
    SCU_EVENT_DVC_RAMP_MUTE       = (1UL << 7),   ///< The volume ramp reached the mute state
} scu_event_t;

#define SCU_EVENT_W1C_MASK                                                \
    (SCU_EVENT_SRC_OUT_OVERFLOW  | SCU_EVENT_SRC_IN_UNDERFLOW |          \
     SCU_EVENT_SRC_IN_OVERFLOW   | SCU_EVENT_SRC_OUT_UNDERFLOW |         \
     SCU_EVENT_CMD_OUT_OVERFLOW)

#define SCU_EVENT_DVC_MASK                                                \
    (SCU_EVENT_DVC_ZERO_CROSS | SCU_EVENT_DVC_RAMP_LEVEL |               \
     SCU_EVENT_DVC_RAMP_MUTE)

#define SCU_EVENT_ALL_MASK    (SCU_EVENT_W1C_MASK | SCU_EVENT_DVC_MASK)

typedef enum e_scu_interrupt_type
{
    SCU_INTERRUPT_TYPE_SRC = 0,
    SCU_INTERRUPT_TYPE_CMD = 1,
} scu_interrupt_type_t;

typedef enum e_scu_cmd_case
{
    SCU_CMD_CASE_CTU_MIX_DVC = 0,
    SCU_CMD_CASE_INPUT0_DVC  = 1,
    SCU_CMD_CASE_INPUT1_DVC  = 2,
    SCU_CMD_CASE_INPUT2_DVC  = 3,
    SCU_CMD_CASE_INPUT3_DVC  = 4,
} scu_cmd_case_t;

typedef enum e_scu_mix_mode
{
    SCU_MIX_MODE_STEP = 0,
    SCU_MIX_MODE_RAMP = 1,
} scu_mix_mode_t;

typedef struct st_scu_timing_cfg
{
    scu_timing_source_t source;

    /*
     * Encoding of DIVRATIO_SEL.
     * 0=/2, 1=/4, ..., 29=/98304.
     */
    uint8_t divider;

    bool use_other_ssiu;
} scu_timing_cfg_t;

typedef struct st_scu_src_cfg
{
    uint32_t input_rate_hz;
    uint32_t output_rate_hz;

    uint8_t               channels;
    scu_audio_bit_width_t bit_width;
    scu_src_mode_t        mode;

    bool sync_input;
    bool sync_output;
    bool zero_on_underflow;
    bool fast_ijc_enable;
    bool dvc_bypass;

    uint8_t input_shift;
    uint8_t output_shift;
    bool    input_shift_right;
    bool    output_shift_right;

    /*
     * false: identity mapping.
     * true: channel_map[output_place] = input_place.
     */
    bool    channel_map_enable;
    uint8_t channel_map[SCU_AUDIO_CHANNEL_MAX];

    scu_timing_cfg_t input_timing;
    scu_timing_cfg_t output_timing;
} scu_src_cfg_t;

typedef struct st_scu_ctu_cfg
{
    uint8_t channels;

    /* 0=no matrix, 1=row0, ..., 4=row0..row3. */
    uint8_t matrix_row_count;

    /*
     * 24-bit signed fixed point:
     * bit23 sign, bit22 integer, bits21:0 fraction.
     */
    uint32_t scale[4][SCU_AUDIO_CHANNEL_MAX];

    /* CPMDR SELOTx encoding. */
    uint8_t output_select[SCU_AUDIO_CHANNEL_MAX];
} scu_ctu_cfg_t;

typedef struct st_scu_mix_cfg
{
    uint8_t        channels;
    scu_mix_mode_t mode;
    uint8_t        ramp_up;
    uint8_t        ramp_down;

    /* 0..1023, each step -0.125 dB; 1023 = -infinity. */
    uint16_t gain[SCU_MIX_INPUT_COUNT];
} scu_mix_cfg_t;

typedef struct st_scu_dvc_cfg
{
    uint8_t               channels;
    scu_audio_bit_width_t bit_width;

    bool digital_volume_enable;
    bool volume_ramp_enable;
    bool zero_cross_enable;

    uint8_t zero_cross_channel_mask;
    uint8_t ramp_channel_mask;
    uint8_t ramp_up;
    uint8_t ramp_down;
    uint16_t ramp_target;
    uint32_t ramp_wait;

    /* Max volume millidecibel for maximum 8 channels. */
    int32_t volume_mdB[SCU_AUDIO_CHANNEL_MAX];
} scu_dvc_cfg_t;

typedef struct st_scu_cmd_cfg
{
    scu_cmd_case_t cmd_case;

    /*
     * 0..9: SRC of this SCU.
     * 10..11: CMD0 and CMD1 of the other SCU (SCU0 selects CMD10 and CMD11, SCU1 selects CMD00
     * and CMD01). This control block cannot check the state of that CMD.
     */
    uint8_t input_select[SCU_CTU_INPUT_COUNT];

    bool    synchronous_timing_from_src;
    uint8_t synchronous_src_id;

    uint8_t output_shift;
    bool    output_shift_right;

    bool    channel_map_enable;
    uint8_t channel_map[SCU_AUDIO_CHANNEL_MAX];

    scu_timing_cfg_t output_timing;

    scu_ctu_cfg_t ctu[SCU_CTU_INPUT_COUNT];
    scu_mix_cfg_t mix;
    scu_dvc_cfg_t dvc;
} scu_cmd_cfg_t;

typedef struct st_scu_dmacpp_link_cfg
{
    uint8_t instance;
    uint8_t channel;

    uint32_t source_address;
    uint32_t destination_address;
    uint8_t  source_request;
    uint8_t  destination_request;
} scu_dmacpp_link_cfg_t;

typedef struct st_scu_resource_set
{
    uint16_t src_mask;
    uint8_t  cmd_mask;
    uint32_t dmacpp_mask[SCU_DMACPP_INSTANCE_COUNT];
} scu_resource_set_t;

typedef struct st_scu_status
{
    /*
     * Raw SRC hardware status.
     *
     * src_status0[]:
     *   bit 16: SRC output overflow
     *   bit  0: SRC input underflow
     *
     * src_status1[]:
     *   bit 16: SRC input overflow
     *   bit  0: SRC output underflow
     */
    uint32_t src_status0[SCU_SRC_CHANNEL_COUNT];
    uint32_t src_status1[SCU_SRC_CHANNEL_COUNT];

    /*
     * Decoded SRC error masks from STATUS0/STATUS1.
     */
    uint16_t src_out_overflow_mask;
    uint16_t src_in_underflow_mask;
    uint16_t src_in_overflow_mask;
    uint16_t src_out_underflow_mask;

    /*
     * Raw SRC-attached DVC status from SRC[m].DVC.DVUSR.
     *
     * [24]    ALLZSTS
     * [23:16] ZSTS[7:0]
     * [4]     VRSTS_LEVEL
     * [3]     VRSTS_MUTE
     * [2:0]   VRSTS
     */
    uint32_t src_dvc_status[SCU_SRC_CHANNEL_COUNT];

    /*
     * Current SRC control state read from SRC[m].CONTROL.
     *
     * These are control-state snapshots, not independent
     * read-only "transfer completed" status flags.
     */
    uint16_t src_start_in_mask;
    uint16_t src_start_out_mask;

    /*
     * Raw CMD.SYSTEM_STATUS and decoded output-overflow mask.
     */
    uint32_t cmd_system_status[SCU_CMD_CHANNEL_COUNT];
    uint8_t  cmd_out_overflow_mask;

    /*
     * Current CMD start_out control state.
     */
    uint8_t cmd_start_out_mask;

    /*
     * Raw CMD DVC status from CMD[n].DVC.DVUSR.
     */
    uint32_t cmd_dvc_status[SCU_CMD_CHANNEL_COUNT];

    /*
     * Raw MIX status and decoded MRPSTS.
     *
     * MRPSTS:
     *   0: ramp level stable
     *   1: ramp down
     *   2: ramp up
     */
    uint32_t mix_status[SCU_CMD_CHANNEL_COUNT];
    uint8_t  mix_ramp_status[SCU_CMD_CHANNEL_COUNT];

    /*
     * Audio-DMACpp DE bit state.
     *
     * Bit n corresponds to Audio-DMACpp channel n.
     */
    uint32_t dmacpp_enable_mask[SCU_DMACPP_INSTANCE_COUNT];
} scu_status_t;

typedef struct st_scu_callback_args
{
    void                * p_context;
    scu_interrupt_type_t  interrupt_type;
    uint8_t               local_id;
    uint32_t              event;
    uint32_t              dvc_status;
} scu_callback_args_t;

typedef void (* scu_callback_t)(scu_callback_args_t * p_args);

typedef struct st_scu_cfg
{
    uint8_t unit;

    /*
     * Maximum number of PDMACHCR.DE polling steps when stopping an
     * Audio-DMACpp channel. Each step waits 1 us with R_BSP_SoftwareDelay().
     */
    uint32_t dmacpp_stop_timeout;

    scu_callback_t p_callback;
    void         * p_context;
} scu_cfg_t;

/** SCU API structure. General SCU functions implemented at the HAL layer follow this API. */
typedef struct st_scu_api
{
    /** Open the SCU unit and initialize the control block.
     * @par Implemented as
     * - @ref R_SCU_Open()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     * @param[in]  p_cfg   Pointer to the SCU configuration.
     */
    fsp_err_t (* open)(scu_ctrl_t * const p_ctrl,
                       scu_cfg_t const * const p_cfg);

    /** Stop all running SCU resources and close the control block.
     * @par Implemented as
     * - @ref R_SCU_Close()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     */
    fsp_err_t (* close)(scu_ctrl_t * const p_ctrl);

    /** Configure one SRC (sampling rate converter) instance.
     * @par Implemented as
     * - @ref R_SCU_SrcConfigure()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     * @param[in]  src_id  Local SRC instance number (0 to SCU_SRC_CHANNEL_COUNT - 1).
     * @param[in]  p_cfg   Pointer to the SRC configuration.
     */
    fsp_err_t (* srcConfigure)(scu_ctrl_t * const p_ctrl,
                               uint8_t src_id,
                               scu_src_cfg_t const * const p_cfg);

    /** Configure one CMD (CTU, MIX and DVC) instance.
     * @par Implemented as
     * - @ref R_SCU_CmdConfigure()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     * @param[in]  cmd_id  Local CMD instance number (0 to SCU_CMD_CHANNEL_COUNT - 1).
     * @param[in]  p_cfg   Pointer to the CMD configuration.
     */
    fsp_err_t (* cmdConfigure)(scu_ctrl_t * const p_ctrl,
                               uint8_t cmd_id,
                               scu_cmd_cfg_t const * const p_cfg);

    /** Configure one Audio-DMACpp channel linking the SCU and the SSIU.
     * @par Implemented as
     * - @ref R_SCU_DmacppConfigure()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     * @param[in]  p_cfg   Pointer to the Audio-DMACpp link configuration.
     */
    fsp_err_t (* dmacppConfigure)(
        scu_ctrl_t * const p_ctrl,
        scu_dmacpp_link_cfg_t const * const p_cfg);

    /** Check that a resource set is configured and not running, so that it can be started.
     * @par Implemented as
     * - @ref R_SCU_Prepare()
     *
     * @param[in]  p_ctrl       Pointer to the SCU control block.
     * @param[in]  p_resources  SRC, CMD and Audio-DMACpp resources to check.
     */
    fsp_err_t (* prepare)(scu_ctrl_t * const p_ctrl,
                          scu_resource_set_t const * const p_resources);

    /** Start the Audio-DMACpp channels, SRC and CMD instances of a resource set.
     * @par Implemented as
     * - @ref R_SCU_Start()
     *
     * @param[in]  p_ctrl       Pointer to the SCU control block.
     * @param[in]  p_resources  SRC, CMD and Audio-DMACpp resources to start.
     */
    fsp_err_t (* start)(scu_ctrl_t * const p_ctrl,
                        scu_resource_set_t const * const p_resources);

    /** Stop the resources of a resource set.
     * @par Implemented as
     * - @ref R_SCU_Stop()
     *
     * @param[in]  p_ctrl       Pointer to the SCU control block.
     * @param[in]  p_resources  SRC, CMD and Audio-DMACpp resources to stop.
     */
    fsp_err_t (* stop)(scu_ctrl_t * const p_ctrl,
                       scu_resource_set_t const * const p_resources);

    /** Reset the resources of a resource set. The resources must be stopped.
     * @par Implemented as
     * - @ref R_SCU_Reset()
     *
     * @param[in]  p_ctrl       Pointer to the SCU control block.
     * @param[in]  p_resources  SRC, CMD and Audio-DMACpp resources to reset.
     */
    fsp_err_t (* reset)(scu_ctrl_t * const p_ctrl,
                        scu_resource_set_t const * const p_resources);

    /** Set the DVC volume of a CMD instance.
     * @par Implemented as
     * - @ref R_SCU_VolumeSet()
     *
     * @param[in]  p_ctrl     Pointer to the SCU control block.
     * @param[in]  dvc_id     Local CMD instance number that owns the DVC.
     * @param[in]  left_mdB   Left channel volume in milli-decibels.
     * @param[in]  right_mdB  Right channel volume in milli-decibels.
     */
    fsp_err_t (* volumeSet)(scu_ctrl_t * const p_ctrl,
                            uint8_t dvc_id,
                            int32_t left_mdB,
                            int32_t right_mdB);

    /** Mute or unmute the DVC of a CMD instance.
     * @par Implemented as
     * - @ref R_SCU_MuteSet()
     *
     * @param[in]  p_ctrl  Pointer to the SCU control block.
     * @param[in]  dvc_id  Local CMD instance number that owns the DVC.
     * @param[in]  mute    true to mute, false to unmute.
     */
    fsp_err_t (* muteSet)(scu_ctrl_t * const p_ctrl,
                          uint8_t dvc_id,
                          bool mute);

    /** Set the gain of one MIX input of a CMD instance.
     * @par Implemented as
     * - @ref R_SCU_MixerGainSet()
     *
     * @param[in]  p_ctrl    Pointer to the SCU control block.
     * @param[in]  cmd_id    Local CMD instance number.
     * @param[in]  input_id  MIX input number (0 to SCU_MIX_INPUT_COUNT - 1).
     * @param[in]  gain_mdB  Gain in milli-decibels, a multiple of 125 from 0 to -127875. -127875 selects
     *                       -infinity (raw setting 1023).
     */
    fsp_err_t (* mixerGainSet)(scu_ctrl_t * const p_ctrl,
                               uint8_t cmd_id,
                               uint8_t input_id,
                               int32_t gain_mdB);

    /** Get the current SCU status.
     * @par Implemented as
     * - @ref R_SCU_StatusGet()
     *
     * @param[in]  p_ctrl    Pointer to the SCU control block.
     * @param[out] p_status  Pointer to store the status.
     */
    fsp_err_t (* statusGet)(scu_ctrl_t * const p_ctrl,
                            scu_status_t * const p_status);

    /** Clear latched SCU error flags.
     * @par Implemented as
     * - @ref R_SCU_ErrorsClear()
     *
     * @param[in]  p_ctrl      Pointer to the SCU control block.
     * @param[in]  error_mask  Error flags to clear.
     */
    fsp_err_t (* errorsClear)(scu_ctrl_t * const p_ctrl,
                              uint32_t error_mask);

    /** Select the events reported through the callback.
     * @par Implemented as
     * - @ref R_SCU_EventMaskSet()
     *
     * @param[in]  p_ctrl      Pointer to the SCU control block.
     * @param[in]  event_mask  Events to report.
     */
    fsp_err_t (* eventMaskSet)(scu_ctrl_t * const p_ctrl,
                               uint32_t event_mask);

    /** Update the user callback and its context.
     * @par Implemented as
     * - @ref R_SCU_CallbackSet()
     *
     * @param[in]  p_ctrl             Pointer to the SCU control block.
     * @param[in]  p_callback         Callback function.
     * @param[in]  p_context          Pointer passed back to the callback.
     * @param[in]  p_callback_memory  Optional callback argument storage (may be NULL).
     */
    fsp_err_t (* callbackSet)(
        scu_ctrl_t * const p_ctrl,
        scu_callback_t p_callback,
        void * const p_context,
        scu_callback_args_t * const p_callback_memory);
} scu_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_scu_instance
{
    scu_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    scu_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    scu_api_t const * p_api;  ///< Pointer to the API structure for this instance
} scu_instance_t;

/** @} (end defgroup SCU_API) */

FSP_FOOTER

#endif
