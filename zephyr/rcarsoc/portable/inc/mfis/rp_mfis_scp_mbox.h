/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef RP_MFIS_SCP_MBOX_H
#define RP_MFIS_SCP_MBOX_H

#include <stdint.h>
#include <errno.h>
#include <stdbool.h>

#if defined(CONFIG_SOC_R8A78000_A720)
#define MFIS_SCP_MAX_CHANNELS  32U
#define MFIS_SCP_DOMAIN_OFFSET 0x00000U
#elif defined(CONFIG_SOC_R8A78000_R52)
#define MFIS_SCP_MAX_CHANNELS  12U
#define MFIS_SCP_DOMAIN_OFFSET 0x20000U
#else
#error "Unsupported SoC for MFIS SCP mailbox"
#endif

int mfis_scp_send_message(uint32_t channel, uint32_t value);
int mfis_scp_get_message(uint32_t channel, uint32_t *msg);
int mfis_scp_trigger_interrupt(uint32_t channel);
int mfis_scp_clear_interrupt(uint32_t channel);
int mfis_scp_check_tx_pending(uint32_t channel, bool *pending);
int mfis_scp_check_rx_pending(uint32_t channel, bool *pending);

#endif /* RP_MFIS_SCP_MBOX_H */
