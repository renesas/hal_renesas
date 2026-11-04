/*
 * Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "bsp_delay.h"
#include "bsp_clock_cfg.h"

/* CNTFRQ: counter frequency, programmed by the boot software (0 if it was not programmed). */
static uint32_t bsp_delay_counter_frequency_get(void)
{
    uint32_t frequency = 0U;

    __asm__ volatile ("mrc p15, 0, %0, c14, c0, 0" : "=r" (frequency));

    return (0U != frequency) ? frequency : BSP_CFG_CLOCK_GENERIC_TIMER_HZ;
}

/* CNTVCT: virtual count. Only the difference of two readings is used, so CNTVOFF does not matter. */
static uint64_t bsp_delay_counter_get(void)
{
    uint32_t low;
    uint32_t high;

    __asm__ volatile ("mrrc p15, 1, %0, %1, c14" : "=r" (low), "=r" (high));

    return ((uint64_t) high << 32U) | (uint64_t) low;
}

void R_BSP_SoftwareDelay(uint32_t delay, bsp_delay_units_t units)
{
    uint64_t const frequency = bsp_delay_counter_frequency_get();

    /* Round up so that the wait is never shorter than requested. */
    uint64_t const ticks = (((uint64_t) delay * frequency) + (uint64_t) units - 1U) / (uint64_t) units;
    uint64_t const start = bsp_delay_counter_get();

    while ((bsp_delay_counter_get() - start) < ticks)
    {
        /* Wait. */
    }
}
