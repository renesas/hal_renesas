/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stddef.h>
#include "mfis/rp_mfis_scp_mbox.h"

#define MFIS_SCP_BASE ((uintptr_t)0x18840000U)

/* MFISASIICR/MFISRSIICR: SCP core to local AP/RT core control register */
#define MFIS_SCP_IICR(ch) (MFIS_SCP_BASE + 0x1000U * (ch) + MFIS_SCP_DOMAIN_OFFSET)
/* MFISASEICR/MFISRSEICR: local AP/RT core to SCP core control register */
#define MFIS_SCP_EICR(ch) (MFIS_SCP_IICR(ch) + 0x04U)
/* MFISASIMBR/MFISRSIMBR: SCP core to local AP/RT core message register */
#define MFIS_SCP_IMBR(ch) (MFIS_SCP_IICR(ch) + 0x40U)
/* MFISASEMBR/MFISRSEMBR: local AP/RT core to SCP core message register */
#define MFIS_SCP_EMBR(ch) (MFIS_SCP_IICR(ch) + 0x44U)

/** @brief Write a message into the AP/RT to SCP message register */
int mfis_scp_send_message(uint32_t channel, uint32_t value)
{
	if (channel >= MFIS_SCP_MAX_CHANNELS) {
		return -EINVAL;
	}

	*(volatile uint32_t *)MFIS_SCP_EMBR(channel) = value;

	return 0;
}

/** @brief Read a message inside the SCP to AP/RT message register */
int mfis_scp_get_message(uint32_t channel, uint32_t *msg)
{
	if ((channel >= MFIS_SCP_MAX_CHANNELS) || (msg == NULL)) {
		return -EINVAL;
	}

	*msg = *(volatile uint32_t *)MFIS_SCP_IMBR(channel);

	return 0;
}

/** @brief Trigger an interrupt from AP/RT to SCP */
int mfis_scp_trigger_interrupt(uint32_t channel)
{
	if (channel >= MFIS_SCP_MAX_CHANNELS) {
		return -EINVAL;
	}

	*(volatile uint32_t *)MFIS_SCP_EICR(channel) = 0x1U;

	return 0;
}

/** @brief Clear an already triggered interrupt from SCP to AP/RT */
int mfis_scp_clear_interrupt(uint32_t channel)
{
	if (channel >= MFIS_SCP_MAX_CHANNELS) {
		return -EINVAL;
	}

	*(volatile uint32_t *)MFIS_SCP_IICR(channel) = 0x0U;

	return 0;
}

/** @brief Check whether the TX (AP/RT-to-SCP) interrupt request bit is still pending */
int mfis_scp_check_tx_pending(uint32_t channel, bool *pending)
{
	uint32_t reg;

	if (channel >= MFIS_SCP_MAX_CHANNELS || pending == NULL) {
		return -EINVAL;
	}

	reg = *(volatile uint32_t *)MFIS_SCP_EICR(channel);
	*pending = (reg & 0x1U) != 0U;

	return 0;
}

/** @brief Check whether the RX (SCP-to-AP/RT) interrupt request bit is still pending */
int mfis_scp_check_rx_pending(uint32_t channel, bool *pending)
{
	uint32_t reg;

	if (channel >= MFIS_SCP_MAX_CHANNELS || pending == NULL) {
		return -EINVAL;
	}

	reg = *(volatile uint32_t *)MFIS_SCP_IICR(channel);
	*pending = (reg & 0x1U) != 0U;

	return 0;
}
