/*
* Copyright (c) 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R8A78000_H
#define R8A78000_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CMSIS-style access qualifiers, in case no CMSIS core header is in scope. */
#ifndef __IOM
 #define __IOM    volatile
#endif
#ifndef __IM
 #define __IM     volatile const
#endif
#ifndef __OM
 #define __OM     volatile
#endif

/***********************************************************************************************************************
 * Instance base addresses
 **********************************************************************************************************************/

/* Base addresses taken from the X5H hardware manual */
#define R_KCRC0_BASE    (0x19100000UL)
#define R_KCRC1_BASE    (0x19110000UL)
#define R_KCRC2_BASE    (0x19120000UL)
#define R_KCRC3_BASE    (0x19130000UL)
#define R_KCRC4_BASE    (0x19140000UL)
#define R_KCRC5_BASE    (0x19150000UL)
#define R_KCRC6_BASE    (0x19160000UL)
#define R_KCRC7_BASE    (0x19170000UL)
#define R_KCRC8_BASE    (0x19180000UL)
#define R_KCRC9_BASE    (0x19190000UL)
#define R_KCRC10_BASE   (0x191A0000UL)
#define R_OSTM0_BASE    (0x1C060000UL)     /*!< OSTM channel 0 base */
#define R_OSTM1_BASE    (0x1C061000UL)     /*!< OSTM channel 1 base */
#define R_OSTM2_BASE    (0x1C062000UL)     /*!< OSTM channel 2 base */
#define R_OSTM3_BASE    (0x1C063000UL)     /*!< OSTM channel 3 base */
#define R_OSTM4_BASE    (0x1C064000UL)     /*!< OSTM channel 4 base */
#define R_OSTM5_BASE    (0x1C065000UL)     /*!< OSTM channel 5 base */
#define R_ECM0_BASE     (0x189A0000UL)     /*!< ECM base */
#define R_TAUD0_BASE    (0xC1392000UL)     /*!< TAUD unit 0 base */
#define R_TAUD1_BASE    (0xC1393000UL)     /*!< TAUD unit 1 base */

/** Number of OSTM channels on X5H. */
#define R_OSTM_CHANNEL_COUNT     (6U)

/*
 * Stride between consecutive OSTM instances. X5H lays the six instances out
 * at a constant 4 KB stride.
 *
 * Note that only the first 0x24 bytes of each 4 KB slot are registers; the
 * rest of the slot is reserved padding.
 */
#define R_OSTM_CHANNEL_STRIDE    (0x00001000UL)

/***********************************************************************************************************************
 * Register layout
 **********************************************************************************************************************/

typedef struct                             /*!< OSTM channel register block (size 0x24) */
{
    union
    {
        __IOM uint32_t OSTMnCMP;           /*!< (@ 0x00) Compare register                                */

        struct
        {
            __IOM uint32_t OSTMnCMP : 32;  /*!< [31..0] Interval mode: down-counter start value.
                                            *           Free-run mode: compare value.                    */
        } OSTMnCMP_b;
    };

    union
    {
        __IOM uint32_t OSTMnCNT;           /*!< (@ 0x04) Counter register                                */

        struct
        {
            __IOM uint32_t OSTMnCNT : 32;  /*!< [31..0] 32-bit counter value                             */
        } OSTMnCNT_b;
    };

    __IM uint32_t RESERVED_08;             /*!< (@ 0x08) reserved on X5H                                 */
    __IM uint32_t RESERVED_0C;             /*!< (@ 0x0C) reserved on X5H                                 */

    union
    {
        __IM uint8_t OSTMnTE;              /*!< (@ 0x10) Count enable status register (read-only)        */

        struct
        {
            __IM uint8_t OSTMnTE : 1;      /*!< [0..0] 0: counter stopped, 1: counter running            */
            uint8_t              : 7;
        } OSTMnTE_b;
    };
    __IM uint8_t  RESERVED4;
    __IM uint16_t RESERVED5;

    union
    {
        __OM uint8_t OSTMnTS;              /*!< (@ 0x14) Count start trigger register (write-only)       */

        struct
        {
            __OM uint8_t OSTMnTS : 1;      /*!< [0..0] Write 1 to start the counter                      */
            uint8_t              : 7;
        } OSTMnTS_b;
    };
    __IM uint8_t  RESERVED6;
    __IM uint16_t RESERVED7;

    union
    {
        __OM uint8_t OSTMnTT;              /*!< (@ 0x18) Count stop trigger register (write-only)        */

        struct
        {
            __OM uint8_t OSTMnTT : 1;      /*!< [0..0] Write 1 to stop the counter                       */
            uint8_t              : 7;
        } OSTMnTT_b;
    };
    __IM uint8_t  RESERVED8;
    __IM uint16_t RESERVED9;
    __IM uint32_t RESERVED10;              /*!< (@ 0x1C) reserved                                        */

    union
    {
        __IOM uint8_t OSTMnCTL;            /*!< (@ 0x20) Control register                                */

        struct
        {
            __IOM uint8_t OSTMnMD0 : 1;    /*!< [0..0] Generate interrupt when the timer starts          */
            __IOM uint8_t OSTMnMD1 : 1;    /*!< [1..1] 0: interval timer mode, 1: free-run compare mode  */
            __IOM uint8_t OSTMnMD2 : 1;    /*!< [2..2] Counter reload at start disable                   */
            uint8_t                : 4;
            __IOM uint8_t OSTMnIE  : 1;    /*!< [7..7] Interrupt enable                                  */
        } OSTMnCTL_b;
    };
} R_OSTMn_Type;                            /*!< Size = 36 (0x24)                                         */

typedef struct                             /*!< ECM register block (size 0xC00)                          */
{
    __IOM uint32_t ECMERRCTLR[64];         /*!< (@ 0x000) Error detection control registers              */
    __IOM uint32_t ECMERRSTSR[64];         /*!< (@ 0x100) Error status registers                         */
    __IOM uint32_t ECMERRINCR[64];         /*!< (@ 0x200) Interrupt-notification control registers       */
    __IOM uint32_t ECMERRRSTR[64];         /*!< (@ 0x300) Reset-output control registers                 */

    __IOM uint32_t ECMERRCNTR[86];         /*!< (@ 0x400) Error count registers m = 0..85                */
    __IM uint8_t  RESERVED_558[0xA8];      /*!< (@ 0x558) reserved                                       */

    __IOM uint32_t ECMERROMKR[64];         /*!< (@ 0x600) External-error-output mask registers           */
    __IOM uint32_t ECMPSSTATCTLRA[64];     /*!< (@ 0x700) Port-safe-state control bank A                 */
    __IOM uint32_t ECMPSSTATCTLRB[64];     /*!< (@ 0x800) Port-safe-state control bank B                 */
    __IOM uint32_t ECMPSSTATCTLRM;         /*!< (@ 0x900) Port-safe-state control main                   */
    __IM uint8_t  RESERVED_904[0x24];      /*!< (@ 0x904) reserved                                       */

    __IOM uint32_t ECMGEIIDR;              /*!< (@ 0x928) Software generate error interrupt ID           */
    __IM uint8_t  RESERVED_92C[0x14];      /*!< (@ 0x92C) reserved                                       */

    __OM uint32_t SAFCLERRENR;             /*!< (@ 0x940) Safety clear-error enable (write-only)         */
    __OM uint32_t SAFSTERRENR;             /*!< (@ 0x944) Safety pseudo-error enable (write-only)        */
    __IOM uint32_t SAFCTLR;                /*!< (@ 0x948) Safety control                                 */
    __IM uint32_t SAFSTSR;                 /*!< (@ 0x94C) Safety status                                  */

    __IM uint8_t  RESERVED_950[0x34];      /*!< (@ 0x950) reserved                                       */
    __IM uint32_t ECMDCLSERMON00R;         /*!< (@ 0x984) DCLS error monitor 0                           */
    __IM uint32_t ECMDCLSERMON01R;         /*!< (@ 0x988) DCLS error monitor 1                           */
    __IM uint8_t  RESERVED_98C[0x74];      /*!< (@ 0x98C) reserved                                       */

    __IOM uint32_t ECMWPCNTR;              /*!< (@ 0xA00) Write-protection control                       */
    __IOM uint32_t ECMWACNTR;              /*!< (@ 0xA04) Write-access control                           */
    __IM uint8_t  RESERVED_A08[0x08];      /*!< (@ 0xA08) reserved                                       */

    __IOM uint32_t ECMEXTRQHLDCNTR;        /*!< (@ 0xA10) External-request hold control                  */
    __IOM uint32_t ECMEXTRQMSKCNTR;        /*!< (@ 0xA14) External-request mask control                  */
    __IM uint32_t ECMEXTRQSTSR;            /*!< (@ 0xA18) External-request status                        */
    __IM uint8_t  RESERVED_A1C[0x0C];      /*!< (@ 0xA1C) reserved                                       */

    __IM uint32_t ECMERRSTSINR;            /*!< (@ 0xA28) Error-status input                             */
    __IOM uint32_t ECMERROUTCTLR;          /*!< (@ 0xA2C) Error-output control                           */
    __IOM uint32_t ECMDYNCTRLR;            /*!< (@ 0xA30) Dynamic-output control                         */
    __IOM uint32_t ECMDYNFREQSELR;         /*!< (@ 0xA34) Dynamic-output frequency select                */
    __IM uint8_t  RESERVED_A38[0x08];      /*!< (@ 0xA38) reserved                                       */

    __IM uint32_t ECMERRINTSTSR0;          /*!< (@ 0xA40) Merged interrupt status 0                      */
    __IM uint32_t ECMERRINTSTSR1;          /*!< (@ 0xA44) Merged interrupt status 1                      */
    __IM uint8_t  RESERVED_A48[0x08];      /*!< (@ 0xA48) reserved                                       */

    __IOM uint32_t ECMDTMCTLR;             /*!< (@ 0xA50) Delay-timer control                            */
    __IM uint32_t ECMDTMR;                 /*!< (@ 0xA54) Delay-timer counter                            */
    __IOM uint32_t ECMDTMCMPR;             /*!< (@ 0xA58) Delay-timer compare                            */
    __IM uint8_t  RESERVED_A5C[0xA4];      /*!< (@ 0xA5C) reserved                                       */

    __IOM uint32_t ECMDTMCFGR[64];         /*!< (@ 0xB00) Delay-timer configuration entries 0..63        */
} R_ECM0_Type;                             /*!< Size = 3072 (0xC00)                                      */

#define R_ECM0    ((R_ECM0_Type *) R_ECM0_BASE)

/***********************************************************************************************************************
 * TAUD register layout
 *
 * Source: R-CarX5H_UM_168_TAUD_r0p70.xlsx, Register Configuration and RegisterDescription.
 * Channel registers have a 4-byte stride; accesses use the documented 8- or 16-bit width.
 **********************************************************************************************************************/

/** Channel Data Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IOM uint16_t TAUDnCDR;

        struct
        {
            __IOM uint16_t TAUDnCDR : 16;
        } TAUDnCDR_b;
    };
    __IM uint8_t RESERVED[2];
} R_TAUD_CDR_Type;

/** Channel Counter Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IM uint16_t TAUDnCNT;

        struct
        {
            __IM uint16_t TAUDnCNT : 16;
        } TAUDnCNT_b;
    };
    __IM uint8_t RESERVED[2];
} R_TAUD_CNT_Type;

/** Channel Mode User Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IOM uint8_t TAUDnCMUR;

        struct
        {
            __IOM uint8_t TAUDnTIS : 2;
            uint8_t  : 6;
        } TAUDnCMUR_b;
    };
    __IM uint8_t RESERVED[3];
} R_TAUD_CMUR_Type;

/** Channel Status Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IM uint8_t TAUDnCSR;

        struct
        {
            __IM uint8_t TAUDnOVF : 1;
            __IM uint8_t TAUDnCSF : 1;
            uint8_t  : 6;
        } TAUDnCSR_b;
    };
    __IM uint8_t RESERVED[3];
} R_TAUD_CSR_Type;

/** Channel Status Clear Trigger Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IOM uint8_t TAUDnCSC;

        struct
        {
            __OM uint8_t TAUDnCLOV : 1;
            uint8_t  : 7;
        } TAUDnCSC_b;
    };
    __IM uint8_t RESERVED[3];
} R_TAUD_CSC_Type;

/** Channel Mode OS Register (one channel, 4-byte stride). */
typedef struct
{
    union
    {
        __IOM uint16_t TAUDnCMOR;

        struct
        {
            __IOM uint16_t TAUDnMD : 5;
            uint16_t  : 1;
            __IOM uint16_t TAUDnCOS : 2;
            __IOM uint16_t TAUDnSTS : 3;
            __IOM uint16_t TAUDnMAS : 1;
            __IOM uint16_t TAUDnCCS : 2;
            __IOM uint16_t TAUDnCKS : 2;
        } TAUDnCMOR_b;
    };
    __IM uint8_t RESERVED[2];
} R_TAUD_CMOR_Type;

/** TAUD unit register block (offsets relative to R_TAUD0_BASE or R_TAUD1_BASE). */
typedef struct
{
    /* 0x000: Channel Data Register. */
    R_TAUD_CDR_Type TAUDnCDR[16];

    /* 0x040: Channel Output Active Level Register. */
    union
    {
        __IOM uint16_t TAUDnTOL;

        struct
        {
            __IOM uint16_t TAUDnTOL00 : 1;
            __IOM uint16_t TAUDnTOL01 : 1;
            __IOM uint16_t TAUDnTOL02 : 1;
            __IOM uint16_t TAUDnTOL03 : 1;
            __IOM uint16_t TAUDnTOL04 : 1;
            __IOM uint16_t TAUDnTOL05 : 1;
            __IOM uint16_t TAUDnTOL06 : 1;
            __IOM uint16_t TAUDnTOL07 : 1;
            __IOM uint16_t TAUDnTOL08 : 1;
            __IOM uint16_t TAUDnTOL09 : 1;
            __IOM uint16_t TAUDnTOL10 : 1;
            __IOM uint16_t TAUDnTOL11 : 1;
            __IOM uint16_t TAUDnTOL12 : 1;
            __IOM uint16_t TAUDnTOL13 : 1;
            __IOM uint16_t TAUDnTOL14 : 1;
            __IOM uint16_t TAUDnTOL15 : 1;
        } TAUDnTOL_b;
    };

    __IM uint8_t RESERVED_042[0x02];

    /* 0x044: Channel Reload Data Trigger Register. */
    union
    {
        __OM uint16_t TAUDnRDT;

        struct
        {
            __OM uint16_t TAUDnRDT00 : 1;
            __OM uint16_t TAUDnRDT01 : 1;
            __OM uint16_t TAUDnRDT02 : 1;
            __OM uint16_t TAUDnRDT03 : 1;
            __OM uint16_t TAUDnRDT04 : 1;
            __OM uint16_t TAUDnRDT05 : 1;
            __OM uint16_t TAUDnRDT06 : 1;
            __OM uint16_t TAUDnRDT07 : 1;
            __OM uint16_t TAUDnRDT08 : 1;
            __OM uint16_t TAUDnRDT09 : 1;
            __OM uint16_t TAUDnRDT10 : 1;
            __OM uint16_t TAUDnRDT11 : 1;
            __OM uint16_t TAUDnRDT12 : 1;
            __OM uint16_t TAUDnRDT13 : 1;
            __OM uint16_t TAUDnRDT14 : 1;
            __OM uint16_t TAUDnRDT15 : 1;
        } TAUDnRDT_b;
    };

    __IM uint8_t RESERVED_046[0x02];

    /* 0x048: Channel Reload Status Register. */
    union
    {
        __IM uint16_t TAUDnRSF;

        struct
        {
            __IM uint16_t TAUDnRSF00 : 1;
            __IM uint16_t TAUDnRSF01 : 1;
            __IM uint16_t TAUDnRSF02 : 1;
            __IM uint16_t TAUDnRSF03 : 1;
            __IM uint16_t TAUDnRSF04 : 1;
            __IM uint16_t TAUDnRSF05 : 1;
            __IM uint16_t TAUDnRSF06 : 1;
            __IM uint16_t TAUDnRSF07 : 1;
            __IM uint16_t TAUDnRSF08 : 1;
            __IM uint16_t TAUDnRSF09 : 1;
            __IM uint16_t TAUDnRSF10 : 1;
            __IM uint16_t TAUDnRSF11 : 1;
            __IM uint16_t TAUDnRSF12 : 1;
            __IM uint16_t TAUDnRSF13 : 1;
            __IM uint16_t TAUDnRSF14 : 1;
            __IM uint16_t TAUDnRSF15 : 1;
        } TAUDnRSF_b;
    };

    __IM uint8_t RESERVED_04A[0x02];

    /* 0x04C: Channel Real-time Output Register. */
    union
    {
        __IOM uint16_t TAUDnTRO;

        struct
        {
            __IOM uint16_t TAUDnTRO00 : 1;
            __IOM uint16_t TAUDnTRO01 : 1;
            __IOM uint16_t TAUDnTRO02 : 1;
            __IOM uint16_t TAUDnTRO03 : 1;
            __IOM uint16_t TAUDnTRO04 : 1;
            __IOM uint16_t TAUDnTRO05 : 1;
            __IOM uint16_t TAUDnTRO06 : 1;
            __IOM uint16_t TAUDnTRO07 : 1;
            __IOM uint16_t TAUDnTRO08 : 1;
            __IOM uint16_t TAUDnTRO09 : 1;
            __IOM uint16_t TAUDnTRO10 : 1;
            __IOM uint16_t TAUDnTRO11 : 1;
            __IOM uint16_t TAUDnTRO12 : 1;
            __IOM uint16_t TAUDnTRO13 : 1;
            __IOM uint16_t TAUDnTRO14 : 1;
            __IOM uint16_t TAUDnTRO15 : 1;
        } TAUDnTRO_b;
    };

    __IM uint8_t RESERVED_04E[0x02];

    /* 0x050: Channel Modulation Output Enable Register. */
    union
    {
        __IOM uint16_t TAUDnTME;

        struct
        {
            __IOM uint16_t TAUDnTME00 : 1;
            __IOM uint16_t TAUDnTME01 : 1;
            __IOM uint16_t TAUDnTME02 : 1;
            __IOM uint16_t TAUDnTME03 : 1;
            __IOM uint16_t TAUDnTME04 : 1;
            __IOM uint16_t TAUDnTME05 : 1;
            __IOM uint16_t TAUDnTME06 : 1;
            __IOM uint16_t TAUDnTME07 : 1;
            __IOM uint16_t TAUDnTME08 : 1;
            __IOM uint16_t TAUDnTME09 : 1;
            __IOM uint16_t TAUDnTME10 : 1;
            __IOM uint16_t TAUDnTME11 : 1;
            __IOM uint16_t TAUDnTME12 : 1;
            __IOM uint16_t TAUDnTME13 : 1;
            __IOM uint16_t TAUDnTME14 : 1;
            __IOM uint16_t TAUDnTME15 : 1;
        } TAUDnTME_b;
    };

    __IM uint8_t RESERVED_052[0x02];

    /* 0x054: Channel Dead Time Output Level Register. */
    union
    {
        __IOM uint16_t TAUDnTDL;

        struct
        {
            __IOM uint16_t TAUDnTDL00 : 1;
            __IOM uint16_t TAUDnTDL01 : 1;
            __IOM uint16_t TAUDnTDL02 : 1;
            __IOM uint16_t TAUDnTDL03 : 1;
            __IOM uint16_t TAUDnTDL04 : 1;
            __IOM uint16_t TAUDnTDL05 : 1;
            __IOM uint16_t TAUDnTDL06 : 1;
            __IOM uint16_t TAUDnTDL07 : 1;
            __IOM uint16_t TAUDnTDL08 : 1;
            __IOM uint16_t TAUDnTDL09 : 1;
            __IOM uint16_t TAUDnTDL10 : 1;
            __IOM uint16_t TAUDnTDL11 : 1;
            __IOM uint16_t TAUDnTDL12 : 1;
            __IOM uint16_t TAUDnTDL13 : 1;
            __IOM uint16_t TAUDnTDL14 : 1;
            __IOM uint16_t TAUDnTDL15 : 1;
        } TAUDnTDL_b;
    };

    __IM uint8_t RESERVED_056[0x02];

    /* 0x058: Channel Output Register. */
    union
    {
        __IOM uint16_t TAUDnTO;

        struct
        {
            __IOM uint16_t TAUDnTO00 : 1;
            __IOM uint16_t TAUDnTO01 : 1;
            __IOM uint16_t TAUDnTO02 : 1;
            __IOM uint16_t TAUDnTO03 : 1;
            __IOM uint16_t TAUDnTO04 : 1;
            __IOM uint16_t TAUDnTO05 : 1;
            __IOM uint16_t TAUDnTO06 : 1;
            __IOM uint16_t TAUDnTO07 : 1;
            __IOM uint16_t TAUDnTO08 : 1;
            __IOM uint16_t TAUDnTO09 : 1;
            __IOM uint16_t TAUDnTO10 : 1;
            __IOM uint16_t TAUDnTO11 : 1;
            __IOM uint16_t TAUDnTO12 : 1;
            __IOM uint16_t TAUDnTO13 : 1;
            __IOM uint16_t TAUDnTO14 : 1;
            __IOM uint16_t TAUDnTO15 : 1;
        } TAUDnTO_b;
    };

    __IM uint8_t RESERVED_05A[0x02];

    /* 0x05C: Channel Output Enable Register. */
    union
    {
        __IOM uint16_t TAUDnTOE;

        struct
        {
            __IOM uint16_t TAUDnTOE00 : 1;
            __IOM uint16_t TAUDnTOE01 : 1;
            __IOM uint16_t TAUDnTOE02 : 1;
            __IOM uint16_t TAUDnTOE03 : 1;
            __IOM uint16_t TAUDnTOE04 : 1;
            __IOM uint16_t TAUDnTOE05 : 1;
            __IOM uint16_t TAUDnTOE06 : 1;
            __IOM uint16_t TAUDnTOE07 : 1;
            __IOM uint16_t TAUDnTOE08 : 1;
            __IOM uint16_t TAUDnTOE09 : 1;
            __IOM uint16_t TAUDnTOE10 : 1;
            __IOM uint16_t TAUDnTOE11 : 1;
            __IOM uint16_t TAUDnTOE12 : 1;
            __IOM uint16_t TAUDnTOE13 : 1;
            __IOM uint16_t TAUDnTOE14 : 1;
            __IOM uint16_t TAUDnTOE15 : 1;
        } TAUDnTOE_b;
    };

    __IM uint8_t RESERVED_05E[0x22];

    /* 0x080: Channel Counter Register. */
    R_TAUD_CNT_Type TAUDnCNT[16];

    /* 0x0C0: Channel Mode User Register. */
    R_TAUD_CMUR_Type TAUDnCMUR[16];

    __IM uint8_t RESERVED_100[0x40];

    /* 0x140: Channel Status Register. */
    R_TAUD_CSR_Type TAUDnCSR[16];

    /* 0x180: Channel Status Clear Trigger Register. */
    R_TAUD_CSC_Type TAUDnCSC[16];

    /* 0x1C0: Channel Enable Status Register. */
    union
    {
        __IM uint16_t TAUDnTE;

        struct
        {
            __IM uint16_t TAUDnTE00 : 1;
            __IM uint16_t TAUDnTE01 : 1;
            __IM uint16_t TAUDnTE02 : 1;
            __IM uint16_t TAUDnTE03 : 1;
            __IM uint16_t TAUDnTE04 : 1;
            __IM uint16_t TAUDnTE05 : 1;
            __IM uint16_t TAUDnTE06 : 1;
            __IM uint16_t TAUDnTE07 : 1;
            __IM uint16_t TAUDnTE08 : 1;
            __IM uint16_t TAUDnTE09 : 1;
            __IM uint16_t TAUDnTE10 : 1;
            __IM uint16_t TAUDnTE11 : 1;
            __IM uint16_t TAUDnTE12 : 1;
            __IM uint16_t TAUDnTE13 : 1;
            __IM uint16_t TAUDnTE14 : 1;
            __IM uint16_t TAUDnTE15 : 1;
        } TAUDnTE_b;
    };

    __IM uint8_t RESERVED_1C2[0x02];

    /* 0x1C4: Channel Start Trigger Register. */
    union
    {
        __OM uint16_t TAUDnTS;

        struct
        {
            __OM uint16_t TAUDnTS00 : 1;
            __OM uint16_t TAUDnTS01 : 1;
            __OM uint16_t TAUDnTS02 : 1;
            __OM uint16_t TAUDnTS03 : 1;
            __OM uint16_t TAUDnTS04 : 1;
            __OM uint16_t TAUDnTS05 : 1;
            __OM uint16_t TAUDnTS06 : 1;
            __OM uint16_t TAUDnTS07 : 1;
            __OM uint16_t TAUDnTS08 : 1;
            __OM uint16_t TAUDnTS09 : 1;
            __OM uint16_t TAUDnTS10 : 1;
            __OM uint16_t TAUDnTS11 : 1;
            __OM uint16_t TAUDnTS12 : 1;
            __OM uint16_t TAUDnTS13 : 1;
            __OM uint16_t TAUDnTS14 : 1;
            __OM uint16_t TAUDnTS15 : 1;
        } TAUDnTS_b;
    };

    __IM uint8_t RESERVED_1C6[0x02];

    /* 0x1C8: Channel Stop Trigger Register. */
    union
    {
        __OM uint16_t TAUDnTT;

        struct
        {
            __OM uint16_t TAUDnTT00 : 1;
            __OM uint16_t TAUDnTT01 : 1;
            __OM uint16_t TAUDnTT02 : 1;
            __OM uint16_t TAUDnTT03 : 1;
            __OM uint16_t TAUDnTT04 : 1;
            __OM uint16_t TAUDnTT05 : 1;
            __OM uint16_t TAUDnTT06 : 1;
            __OM uint16_t TAUDnTT07 : 1;
            __OM uint16_t TAUDnTT08 : 1;
            __OM uint16_t TAUDnTT09 : 1;
            __OM uint16_t TAUDnTT10 : 1;
            __OM uint16_t TAUDnTT11 : 1;
            __OM uint16_t TAUDnTT12 : 1;
            __OM uint16_t TAUDnTT13 : 1;
            __OM uint16_t TAUDnTT14 : 1;
            __OM uint16_t TAUDnTT15 : 1;
        } TAUDnTT_b;
    };

    __IM uint8_t RESERVED_1CA[0x36];

    /* 0x200: Channel Mode OS Register. */
    R_TAUD_CMOR_Type TAUDnCMOR[16];

    /* 0x240: Prescaler Clock Select Register. */
    union
    {
        __IOM uint16_t TAUDnTPS;

        struct
        {
            __IOM uint16_t TAUDnPRS0 : 4;
            __IOM uint16_t TAUDnPRS1 : 4;
            __IOM uint16_t TAUDnPRS2 : 4;
            __IOM uint16_t TAUDnPRS3 : 4;
        } TAUDnTPS_b;
    };

    __IM uint8_t RESERVED_242[0x02];

    /* 0x244: Prescaler Baud Rate Setting Register. */
    union
    {
        __IOM uint8_t TAUDnBRS;

        struct
        {
            __IOM uint8_t TAUDnBRS : 8;
        } TAUDnBRS_b;
    };

    __IM uint8_t RESERVED_245[0x03];

    /* 0x248: Channel Output Mode Register. */
    union
    {
        __IOM uint16_t TAUDnTOM;

        struct
        {
            __IOM uint16_t TAUDnTOM00 : 1;
            __IOM uint16_t TAUDnTOM01 : 1;
            __IOM uint16_t TAUDnTOM02 : 1;
            __IOM uint16_t TAUDnTOM03 : 1;
            __IOM uint16_t TAUDnTOM04 : 1;
            __IOM uint16_t TAUDnTOM05 : 1;
            __IOM uint16_t TAUDnTOM06 : 1;
            __IOM uint16_t TAUDnTOM07 : 1;
            __IOM uint16_t TAUDnTOM08 : 1;
            __IOM uint16_t TAUDnTOM09 : 1;
            __IOM uint16_t TAUDnTOM10 : 1;
            __IOM uint16_t TAUDnTOM11 : 1;
            __IOM uint16_t TAUDnTOM12 : 1;
            __IOM uint16_t TAUDnTOM13 : 1;
            __IOM uint16_t TAUDnTOM14 : 1;
            __IOM uint16_t TAUDnTOM15 : 1;
        } TAUDnTOM_b;
    };

    __IM uint8_t RESERVED_24A[0x02];

    /* 0x24C: Channel Output Configuration Register. */
    union
    {
        __IOM uint16_t TAUDnTOC;

        struct
        {
            __IOM uint16_t TAUDnTOC00 : 1;
            __IOM uint16_t TAUDnTOC01 : 1;
            __IOM uint16_t TAUDnTOC02 : 1;
            __IOM uint16_t TAUDnTOC03 : 1;
            __IOM uint16_t TAUDnTOC04 : 1;
            __IOM uint16_t TAUDnTOC05 : 1;
            __IOM uint16_t TAUDnTOC06 : 1;
            __IOM uint16_t TAUDnTOC07 : 1;
            __IOM uint16_t TAUDnTOC08 : 1;
            __IOM uint16_t TAUDnTOC09 : 1;
            __IOM uint16_t TAUDnTOC10 : 1;
            __IOM uint16_t TAUDnTOC11 : 1;
            __IOM uint16_t TAUDnTOC12 : 1;
            __IOM uint16_t TAUDnTOC13 : 1;
            __IOM uint16_t TAUDnTOC14 : 1;
            __IOM uint16_t TAUDnTOC15 : 1;
        } TAUDnTOC_b;
    };

    __IM uint8_t RESERVED_24E[0x02];

    /* 0x250: Channel Dead Time Output Enable Register. */
    union
    {
        __IOM uint16_t TAUDnTDE;

        struct
        {
            __IOM uint16_t TAUDnTDE00 : 1;
            __IOM uint16_t TAUDnTDE01 : 1;
            __IOM uint16_t TAUDnTDE02 : 1;
            __IOM uint16_t TAUDnTDE03 : 1;
            __IOM uint16_t TAUDnTDE04 : 1;
            __IOM uint16_t TAUDnTDE05 : 1;
            __IOM uint16_t TAUDnTDE06 : 1;
            __IOM uint16_t TAUDnTDE07 : 1;
            __IOM uint16_t TAUDnTDE08 : 1;
            __IOM uint16_t TAUDnTDE09 : 1;
            __IOM uint16_t TAUDnTDE10 : 1;
            __IOM uint16_t TAUDnTDE11 : 1;
            __IOM uint16_t TAUDnTDE12 : 1;
            __IOM uint16_t TAUDnTDE13 : 1;
            __IOM uint16_t TAUDnTDE14 : 1;
            __IOM uint16_t TAUDnTDE15 : 1;
        } TAUDnTDE_b;
    };

    __IM uint8_t RESERVED_252[0x02];

    /* 0x254: Channel Dead Time Output Mode Register. */
    union
    {
        __IOM uint16_t TAUDnTDM;

        struct
        {
            __IOM uint16_t TAUDnTDM00 : 1;
            __IOM uint16_t TAUDnTDM01 : 1;
            __IOM uint16_t TAUDnTDM02 : 1;
            __IOM uint16_t TAUDnTDM03 : 1;
            __IOM uint16_t TAUDnTDM04 : 1;
            __IOM uint16_t TAUDnTDM05 : 1;
            __IOM uint16_t TAUDnTDM06 : 1;
            __IOM uint16_t TAUDnTDM07 : 1;
            __IOM uint16_t TAUDnTDM08 : 1;
            __IOM uint16_t TAUDnTDM09 : 1;
            __IOM uint16_t TAUDnTDM10 : 1;
            __IOM uint16_t TAUDnTDM11 : 1;
            __IOM uint16_t TAUDnTDM12 : 1;
            __IOM uint16_t TAUDnTDM13 : 1;
            __IOM uint16_t TAUDnTDM14 : 1;
            __IOM uint16_t TAUDnTDM15 : 1;
        } TAUDnTDM_b;
    };

    __IM uint8_t RESERVED_256[0x02];

    /* 0x258: Channel Real-time Output Enable Register. */
    union
    {
        __IOM uint16_t TAUDnTRE;

        struct
        {
            __IOM uint16_t TAUDnTRE00 : 1;
            __IOM uint16_t TAUDnTRE01 : 1;
            __IOM uint16_t TAUDnTRE02 : 1;
            __IOM uint16_t TAUDnTRE03 : 1;
            __IOM uint16_t TAUDnTRE04 : 1;
            __IOM uint16_t TAUDnTRE05 : 1;
            __IOM uint16_t TAUDnTRE06 : 1;
            __IOM uint16_t TAUDnTRE07 : 1;
            __IOM uint16_t TAUDnTRE08 : 1;
            __IOM uint16_t TAUDnTRE09 : 1;
            __IOM uint16_t TAUDnTRE10 : 1;
            __IOM uint16_t TAUDnTRE11 : 1;
            __IOM uint16_t TAUDnTRE12 : 1;
            __IOM uint16_t TAUDnTRE13 : 1;
            __IOM uint16_t TAUDnTRE14 : 1;
            __IOM uint16_t TAUDnTRE15 : 1;
        } TAUDnTRE_b;
    };

    __IM uint8_t RESERVED_25A[0x02];

    /* 0x25C: Channel Real-time Output Control Register. */
    union
    {
        __IOM uint16_t TAUDnTRC;

        struct
        {
            __IOM uint16_t TAUDnTRC00 : 1;
            __IOM uint16_t TAUDnTRC01 : 1;
            __IOM uint16_t TAUDnTRC02 : 1;
            __IOM uint16_t TAUDnTRC03 : 1;
            __IOM uint16_t TAUDnTRC04 : 1;
            __IOM uint16_t TAUDnTRC05 : 1;
            __IOM uint16_t TAUDnTRC06 : 1;
            __IOM uint16_t TAUDnTRC07 : 1;
            __IOM uint16_t TAUDnTRC08 : 1;
            __IOM uint16_t TAUDnTRC09 : 1;
            __IOM uint16_t TAUDnTRC10 : 1;
            __IOM uint16_t TAUDnTRC11 : 1;
            __IOM uint16_t TAUDnTRC12 : 1;
            __IOM uint16_t TAUDnTRC13 : 1;
            __IOM uint16_t TAUDnTRC14 : 1;
            __IOM uint16_t TAUDnTRC15 : 1;
        } TAUDnTRC_b;
    };

    __IM uint8_t RESERVED_25E[0x02];

    /* 0x260: Channel Reload Data Enable Register. */
    union
    {
        __IOM uint16_t TAUDnRDE;

        struct
        {
            __IOM uint16_t TAUDnRDE00 : 1;
            __IOM uint16_t TAUDnRDE01 : 1;
            __IOM uint16_t TAUDnRDE02 : 1;
            __IOM uint16_t TAUDnRDE03 : 1;
            __IOM uint16_t TAUDnRDE04 : 1;
            __IOM uint16_t TAUDnRDE05 : 1;
            __IOM uint16_t TAUDnRDE06 : 1;
            __IOM uint16_t TAUDnRDE07 : 1;
            __IOM uint16_t TAUDnRDE08 : 1;
            __IOM uint16_t TAUDnRDE09 : 1;
            __IOM uint16_t TAUDnRDE10 : 1;
            __IOM uint16_t TAUDnRDE11 : 1;
            __IOM uint16_t TAUDnRDE12 : 1;
            __IOM uint16_t TAUDnRDE13 : 1;
            __IOM uint16_t TAUDnRDE14 : 1;
            __IOM uint16_t TAUDnRDE15 : 1;
        } TAUDnRDE_b;
    };

    __IM uint8_t RESERVED_262[0x02];

    /* 0x264: Channel Reload Data Mode Register. */
    union
    {
        __IOM uint16_t TAUDnRDM;

        struct
        {
            __IOM uint16_t TAUDnRDM00 : 1;
            __IOM uint16_t TAUDnRDM01 : 1;
            __IOM uint16_t TAUDnRDM02 : 1;
            __IOM uint16_t TAUDnRDM03 : 1;
            __IOM uint16_t TAUDnRDM04 : 1;
            __IOM uint16_t TAUDnRDM05 : 1;
            __IOM uint16_t TAUDnRDM06 : 1;
            __IOM uint16_t TAUDnRDM07 : 1;
            __IOM uint16_t TAUDnRDM08 : 1;
            __IOM uint16_t TAUDnRDM09 : 1;
            __IOM uint16_t TAUDnRDM10 : 1;
            __IOM uint16_t TAUDnRDM11 : 1;
            __IOM uint16_t TAUDnRDM12 : 1;
            __IOM uint16_t TAUDnRDM13 : 1;
            __IOM uint16_t TAUDnRDM14 : 1;
            __IOM uint16_t TAUDnRDM15 : 1;
        } TAUDnRDM_b;
    };

    __IM uint8_t RESERVED_266[0x02];

    /* 0x268: Channel Reload Data Control Channel Select Register. */
    union
    {
        __IOM uint16_t TAUDnRDS;

        struct
        {
            __IOM uint16_t TAUDnRDS00 : 1;
            __IOM uint16_t TAUDnRDS01 : 1;
            __IOM uint16_t TAUDnRDS02 : 1;
            __IOM uint16_t TAUDnRDS03 : 1;
            __IOM uint16_t TAUDnRDS04 : 1;
            __IOM uint16_t TAUDnRDS05 : 1;
            __IOM uint16_t TAUDnRDS06 : 1;
            __IOM uint16_t TAUDnRDS07 : 1;
            __IOM uint16_t TAUDnRDS08 : 1;
            __IOM uint16_t TAUDnRDS09 : 1;
            __IOM uint16_t TAUDnRDS10 : 1;
            __IOM uint16_t TAUDnRDS11 : 1;
            __IOM uint16_t TAUDnRDS12 : 1;
            __IOM uint16_t TAUDnRDS13 : 1;
            __IOM uint16_t TAUDnRDS14 : 1;
            __IOM uint16_t TAUDnRDS15 : 1;
        } TAUDnRDS_b;
    };

    __IM uint8_t RESERVED_26A[0x02];

    /* 0x26C: Channel Reload Data Control Register. */
    union
    {
        __IOM uint16_t TAUDnRDC;

        struct
        {
            __IOM uint16_t TAUDnRDC00 : 1;
            __IOM uint16_t TAUDnRDC01 : 1;
            __IOM uint16_t TAUDnRDC02 : 1;
            __IOM uint16_t TAUDnRDC03 : 1;
            __IOM uint16_t TAUDnRDC04 : 1;
            __IOM uint16_t TAUDnRDC05 : 1;
            __IOM uint16_t TAUDnRDC06 : 1;
            __IOM uint16_t TAUDnRDC07 : 1;
            __IOM uint16_t TAUDnRDC08 : 1;
            __IOM uint16_t TAUDnRDC09 : 1;
            __IOM uint16_t TAUDnRDC10 : 1;
            __IOM uint16_t TAUDnRDC11 : 1;
            __IOM uint16_t TAUDnRDC12 : 1;
            __IOM uint16_t TAUDnRDC13 : 1;
            __IOM uint16_t TAUDnRDC14 : 1;
            __IOM uint16_t TAUDnRDC15 : 1;
        } TAUDnRDC_b;
    };
} R_TAUD_Type;                            /*!< Size = 622 (0x26E) */

/***********************************************************************************************************************
 * TAUD instance pointers
 **********************************************************************************************************************/
#define R_TAUD0    ((R_TAUD_Type *) R_TAUD0_BASE)
#define R_TAUD1    ((R_TAUD_Type *) R_TAUD1_BASE)

typedef struct                             /*!< KCRC structure (size 0xB4) */
{
    __IOM uint32_t DIN;
    __IM uint32_t RESERVED0[31];
    __IOM uint32_t DOUT;
    __IM uint32_t RESERVED1[3];
    __IOM uint32_t CTL;
    __IM uint32_t RESERVED2[3];
    __IOM uint32_t POLY;
    __IM uint32_t RESERVED3[3];
    __IOM uint32_t XOR;
} R_KCRC_Type;                            /*!< Size = 180 (0xB4)                                         */


/***********************************************************************************************************************
 * Bitfield masks
 **********************************************************************************************************************/
#define R_OSTMn_OSTMnCTL_OSTMnMD0_Msk    (0x01UL)
#define R_OSTMn_OSTMnCTL_OSTMnMD1_Msk    (0x02UL)
#define R_OSTMn_OSTMnCTL_OSTMnMD2_Msk    (0x04UL)
#define R_OSTMn_OSTMnCTL_OSTMnIE_Msk     (0x80UL)

#define R_ECM0_SAFCTLR_DBGEN_Msk              (0x80000000UL)
#define R_ECM0_SAFCTLR_REGSEL_Msk             (0x0000003FUL)

/* =========================================================================================================================== */
/* ================                                           R_CRC                                           ================ */
/* =========================================================================================================================== */

/* ========================================================   CTL   ========================================================= */
#define R_KCRC_CTL_PSIZE_Pos             (16UL)         /*!< PSIZE (Bit 16)                                        */
#define R_KCRC_CTL_PSIZE_Msk             (0x1F0000UL)   /*!< PSIZE (Bitfield-Mask: 0x1F)                           */
#define R_KCRC_CTL_CMD0_Pos              (8UL)          /*!< CMD0 (Bit 8)                                          */
#define R_KCRC_CTL_CMD0_Msk              (0x100UL)      /*!< CMD0 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_CMD1_Pos              (5UL)          /*!< CMD1 (Bit 5)                                          */
#define R_KCRC_CTL_CMD1_Msk              (0x20UL)       /*!< CMD1 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_CMD2_Pos              (4UL)          /*!< CMD2 (Bit 4)                                          */
#define R_KCRC_CTL_CMD2_Msk              (0x10UL)       /*!< CMD2 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_DW_Pos                (0UL)          /*!< DW (Bit 0)                                            */
#define R_KCRC_CTL_DW_Msk                (0x7UL)        /*!< DW (Bitfield-Mask: 0x07)                              */

#define R_ECM0_SAFCTLR_DBGEN_Msk              (0x80000000UL)
#define R_ECM0_SAFCTLR_REGSEL_Msk             (0x0000003FUL)

/* =========================================================================================================================== */
/* ================                                           R_CRC                                           ================ */
/* =========================================================================================================================== */

/* ========================================================   CTL   ========================================================= */
#define R_KCRC_CTL_PSIZE_Pos             (16UL)         /*!< PSIZE (Bit 16)                                        */
#define R_KCRC_CTL_PSIZE_Msk             (0x1F0000UL)   /*!< PSIZE (Bitfield-Mask: 0x1F)                           */
#define R_KCRC_CTL_CMD0_Pos              (8UL)          /*!< CMD0 (Bit 8)                                          */
#define R_KCRC_CTL_CMD0_Msk              (0x100UL)      /*!< CMD0 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_CMD1_Pos              (5UL)          /*!< CMD1 (Bit 5)                                          */
#define R_KCRC_CTL_CMD1_Msk              (0x20UL)       /*!< CMD1 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_CMD2_Pos              (4UL)          /*!< CMD2 (Bit 4)                                          */
#define R_KCRC_CTL_CMD2_Msk              (0x10UL)       /*!< CMD2 (Bitfield-Mask: 0x01)                            */
#define R_KCRC_CTL_DW_Pos                (0UL)          /*!< DW (Bit 0)                                            */
#define R_KCRC_CTL_DW_Msk                (0x7UL)        /*!< DW (Bitfield-Mask: 0x07)                              */

/***********************************************************************************************************************
 * SCU and Audio-DMACpp registers (all registers must be accessed as 32-bit longwords)
 **********************************************************************************************************************/

/*------------------------------------------------------------------------------
 * General constants
 *----------------------------------------------------------------------------*/

#define R_AUDIO_DMACPP_CHANNEL_COUNT         (29U)

/*------------------------------------------------------------------------------
 * SCU register base addresses
 *----------------------------------------------------------------------------*/

#define R_SCU0_BASE                          (0xEC500000UL)
#define R_SCU1_BASE                          (0xED500000UL)

#define R_SCU_BASE(instance) \
    (((uint32_t) (instance) == 0U) ? R_SCU0_BASE : R_SCU1_BASE)

/*------------------------------------------------------------------------------
 * SCU Audio-DMAC data-window base addresses
 *----------------------------------------------------------------------------*/

/*
 * Audio-DMAC windows:
 *
 * SRC input  : ADMA[p] + 0x00000 + m * 0x1000
 * SRC output : ADMA[p] + 0x10000 + m * 0x1000
 * CMD output : ADMA[p] + 0x20000 + n * 0x1000
 */
#define R_SCU_ADMA0_BASE                     (0xEC000000UL)
#define R_SCU_ADMA1_BASE                     (0xED000000UL)

#define R_SCU_ADMA_BASE(instance) \
    (((uint32_t) (instance) == 0U) ? R_SCU_ADMA0_BASE : R_SCU_ADMA1_BASE)

/*------------------------------------------------------------------------------
 * SCU Audio-DMACpp data-window base addresses
 *----------------------------------------------------------------------------*/

/*
 * Audio-DMACpp windows:
 *
 * SRC input  : PDMA[p] + 0x0000 + m * 0x0400
 * SRC output : PDMA[p] + 0x4000 + m * 0x0400
 * CMD output : PDMA[p] + 0x8000 + n * 0x0400
 */
#define R_SCU_PDMA0_BASE                     (0xEC300000UL)
#define R_SCU_PDMA1_BASE                     (0xED300000UL)

#define R_SCU_PDMA_BASE(instance) \
    (((uint32_t) (instance) == 0U) ? R_SCU_PDMA0_BASE : R_SCU_PDMA1_BASE)

/*------------------------------------------------------------------------------
 * Audio-DMACpp instance base addresses
 *----------------------------------------------------------------------------*/

#define R_AUDIO_DMACPP00_BASE                (0xEC740000UL)
#define R_AUDIO_DMACPP10_BASE                (0xEC760000UL)
#define R_AUDIO_DMACPP02_BASE                (0xEC780000UL)
#define R_AUDIO_DMACPP12_BASE                (0xEC7A0000UL)
#define R_AUDIO_DMACPP01_BASE                (0xED740000UL)
#define R_AUDIO_DMACPP11_BASE                (0xED760000UL)

/*
 * Audio-DMACpp instances connected to each SCU.
 *
 *   slot 0: Audio-DMACpp0p  SCUp <-> SSIUp  (module p)
 *   slot 1: Audio-DMACpp1p  SCUp <-> SSIUp  (module p)
 *   slot 2: module 2        SCU0 <-> SSIU1 (Audio-DMACpp12),
 *                           SCU1 <-> SSIU0 (Audio-DMACpp02)
 */
#define R_SCU_DMACPP_SLOT_BASE(unit, slot)                                   \
    (((uint32_t) (unit) == 0U) ?                                             \
     (((uint32_t) (slot) == 0U) ? R_AUDIO_DMACPP00_BASE :                    \
      (((uint32_t) (slot) == 1U) ? R_AUDIO_DMACPP10_BASE :                   \
       R_AUDIO_DMACPP12_BASE)) :                                             \
     (((uint32_t) (slot) == 0U) ? R_AUDIO_DMACPP01_BASE :                    \
      (((uint32_t) (slot) == 1U) ? R_AUDIO_DMACPP11_BASE :                   \
       R_AUDIO_DMACPP02_BASE)))

/*
 * SSIU data ports seen by Audio-DMACpp (SSI[i]_..._BUSIFp).
 * i = SSIU group: 0 for SSI0..SSI9 (SSIU00..09), 1 for SSI10..SSI19.
 */
#define R_SSIU_PDMA0_BASE                    (0xEC400000UL)
#define R_SSIU_PDMA1_BASE                    (0xED400000UL)

#define R_SSIU_PDMA_BASE(i) \
    (((uint32_t) (i) == 0U) ? R_SSIU_PDMA0_BASE : R_SSIU_PDMA1_BASE)

/* SSI5..SSI8 of a group have a single BUSIF: SSI[i]_[ssi]_BUSIFp. */
#define R_SSIU_PDMA_SSI_SINGLE_ADDR(i, ssi) \
    (R_SSIU_PDMA_BASE(i) + ((uint32_t) (ssi) << 12))

/*==============================================================================
 * Common SCU register types
 *============================================================================*/

/*------------------------------------------------------------------------------
 * BUSIF MODE
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t dma      : 1;   /* [0] DMA access; must be 1 */
        uint32_t                 : 15;
        __IOM uint32_t sft_num  : 4;   /* [19:16] Shift count */
        __IOM uint32_t sft_dir  : 1;   /* [20] 0:left, 1:right */
        uint32_t                 : 11;
    } b;
} R_SCU_BUSIF_MODE_Type;

/*------------------------------------------------------------------------------
 * BUSIF DALIGN
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    /*
     * Valid for SRC0/1/3/4 and CMD.
     * Bits 3,7,11,...,31 are reserved and remain zero.
     */
    struct
    {
        __IOM uint32_t place0 : 3;
        uint32_t              : 1;
        __IOM uint32_t place1 : 3;
        uint32_t              : 1;
        __IOM uint32_t place2 : 3;
        uint32_t              : 1;
        __IOM uint32_t place3 : 3;
        uint32_t              : 1;
        __IOM uint32_t place4 : 3;
        uint32_t              : 1;
        __IOM uint32_t place5 : 3;
        uint32_t              : 1;
        __IOM uint32_t place6 : 3;
        uint32_t              : 1;
        __IOM uint32_t place7 : 3;
        uint32_t              : 1;
    } multi_b;

    /*
     * Valid for SRC2 and SRC5..SRC9.
     */
    struct
    {
        __IOM uint32_t place0 : 1;
        uint32_t              : 3;
        __IOM uint32_t place1 : 1;
        uint32_t              : 27;
    } stereo_b;
} R_SCU_BUSIF_DALIGN_Type;

/*------------------------------------------------------------------------------
 * SRC MODE
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t src       : 1;  /* [0] Enable SRC function */
        uint32_t                  : 15;
        __IOM uint32_t uf_data   : 1;  /* [16] Underflow output */
        uint32_t                  : 7;
        __IOM uint32_t sync_in   : 1;  /* [24] Synchronous input */
        __IOM uint32_t sync_out  : 1;  /* [25] Synchronous output */
        uint32_t                  : 6;
    } b;
} R_SCU_SRC_MODE_Type;

/*------------------------------------------------------------------------------
 * SRC CONTROL
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t start_in  : 1;  /* [0] */
        uint32_t                  : 3;
        __IOM uint32_t start_out : 1;  /* [4] */
        uint32_t                  : 27;
    } b;
} R_SCU_SRC_CONTROL_Type;

/*------------------------------------------------------------------------------
 * SRC STATUS/INTERRUPT
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t underflow : 1;
        uint32_t                  : 15;
        __IOM uint32_t overflow  : 1;
        uint32_t                  : 15;
    } b;
} R_SCU_SRC_STATUS_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t underflow_ie : 1;
        uint32_t                     : 15;
        __IOM uint32_t overflow_ie  : 1;
        uint32_t                     : 15;
    } b;
} R_SCU_SRC_INT_ENABLE_Type;

/*------------------------------------------------------------------------------
 * Software reset and initialization
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t SWRST : 1;
        uint32_t             : 31;
    } b;
} R_SCU_SWRSR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t INIT : 1;
        uint32_t            : 31;
    } b;
} R_SCU_INIT_Type;

/*------------------------------------------------------------------------------
 * Audio information
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t CHNUM : 4;
        uint32_t              : 12;
        __IOM uint32_t OTBL  : 5;
        uint32_t              : 11;
    } b;
} R_SCU_ADINR_Type;

/* CTU/MIX ADINR has only CHNUM. */
typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t CHNUM : 4;
        uint32_t              : 28;
    } b;
} R_SCU_CHNUM_Type;

/*------------------------------------------------------------------------------
 * SRC IFS control
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t INTIFSEN          : 1;
        uint32_t                         : 15;
        __IOM uint32_t fast_ijc_restart  : 4;
        __IOM uint32_t fast_ijc_stable   : 4;
        uint32_t                         : 7;
        __IOM uint32_t fast_ijc_en       : 1;
    } b;
} R_SCU_SRC_IFSCR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t INTIFS : 28;
        uint32_t               : 4;
    } b;
} R_SCU_SRC_IFSVR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t SRCMD : 1;
        uint32_t              : 3;
        __IOM uint32_t fixed4 : 1;
        uint32_t              : 3;
        __IOM uint32_t fixed8 : 1;
        uint32_t              : 3;
        __IOM uint32_t fixed12 : 1;
        uint32_t               : 3;
        __IOM uint32_t fixed16 : 1;
        uint32_t               : 15;
    } b;
} R_SCU_SRC_SRCCR_Type;

/*------------------------------------------------------------------------------
 * SRC buffer sizes
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        uint32_t                   : 16;
        __IOM uint32_t BUFDATA    : 11;
        uint32_t                   : 5;
    } b;
} R_SCU_SRC_BSDSR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t IJECSIZE : 9;
        uint32_t                 : 7;
        __IOM uint32_t IJECPREC : 6;
        uint32_t                 : 10;
    } b;
} R_SCU_SRC_BSISR_Type;

/*------------------------------------------------------------------------------
 * Timing selection
 *----------------------------------------------------------------------------*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t DIVRATIO_SEL : 5;
        uint32_t                     : 3;
        __IOM uint32_t DIVCLK_SEL   : 5;
        __IOM uint32_t ws_sel       : 1;
        uint32_t                     : 18;
    } b;
} R_SCU_TIMSEL_Type;

/*==============================================================================
 * DVC register types
 *============================================================================*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t ZCMD : 1;
        uint32_t             : 3;
        __IOM uint32_t VRMD : 1;
        uint32_t             : 3;
        __IOM uint32_t VVMD : 1;
        uint32_t             : 23;
    } b;
} R_SCU_DVC_DVUCR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t CH0 : 1;
        __IOM uint32_t CH1 : 1;
        __IOM uint32_t CH2 : 1;
        __IOM uint32_t CH3 : 1;
        __IOM uint32_t CH4 : 1;
        __IOM uint32_t CH5 : 1;
        __IOM uint32_t CH6 : 1;
        __IOM uint32_t CH7 : 1;
        uint32_t            : 24;
    } b;
} R_SCU_DVC_CHANNEL_ENABLE_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t VRPDDW : 5;
        uint32_t               : 3;
        __IOM uint32_t VRPDUP : 5;
        uint32_t               : 19;
    } b;
} R_SCU_DVC_VRPDR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t VRDB : 10;
        uint32_t             : 22;
    } b;
} R_SCU_DVC_VRDBR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t VRWT : 24;
        uint32_t             : 8;
    } b;
} R_SCU_DVC_VRWTR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t fraction : 20;
        __IOM uint32_t integer  : 3;
        __IOM uint32_t sign     : 1;
        uint32_t                 : 8;
    } b;
} R_SCU_DVC_VOL_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t DVCEN : 1;
        uint32_t             : 31;
    } b;
} R_SCU_DVC_DVUER_Type;

typedef union
{
    __IM uint32_t WORD;

    struct
    {
        __IM uint32_t VRSTS       : 3;
        __IM uint32_t VRSTS_MUTE  : 1;
        __IM uint32_t VRSTS_LEVEL : 1;
        uint32_t                   : 11;
        __IM uint32_t ZSTS0       : 1;
        __IM uint32_t ZSTS1       : 1;
        __IM uint32_t ZSTS2       : 1;
        __IM uint32_t ZSTS3       : 1;
        __IM uint32_t ZSTS4       : 1;
        __IM uint32_t ZSTS5       : 1;
        __IM uint32_t ZSTS6       : 1;
        __IM uint32_t ZSTS7       : 1;
        __IM uint32_t ALLZSTS     : 1;
        uint32_t                   : 7;
    } b;
} R_SCU_DVC_DVUSR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        uint32_t                      : 3;
        __IOM uint32_t VRSTS_MUTE_ie  : 1;
        __IOM uint32_t VRSTS_LEVEL_ie : 1;
        uint32_t                      : 11;
        __IOM uint32_t ZSTS0_ie       : 1;
        __IOM uint32_t ZSTS1_ie       : 1;
        __IOM uint32_t ZSTS2_ie       : 1;
        __IOM uint32_t ZSTS3_ie       : 1;
        __IOM uint32_t ZSTS4_ie       : 1;
        __IOM uint32_t ZSTS5_ie       : 1;
        __IOM uint32_t ZSTS6_ie       : 1;
        __IOM uint32_t ZSTS7_ie       : 1;
        __IOM uint32_t ALLZSTS_ie     : 1;
        uint32_t                      : 7;
    } b;
} R_SCU_DVC_DVIER_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t bypass : 1;
        uint32_t              : 31;
    } b;
} R_SCU_DVC_DVUCR2_Type;

/*==============================================================================
 * SRC-attached DVC layout: SRC offset 0xE00
 *============================================================================*/

typedef struct
{
    R_SCU_SWRSR_Type              SWRSR;       /* 0x00 */
    R_SCU_INIT_Type               DVUIR;       /* 0x04 */
    R_SCU_ADINR_Type              ADINR;       /* 0x08 */
    __IM uint32_t                 RESERVED_0C; /* 0x0C */
    R_SCU_DVC_DVUCR_Type          DVUCR;       /* 0x10 */
    R_SCU_DVC_CHANNEL_ENABLE_Type ZCMCR;       /* 0x14 */
    R_SCU_DVC_CHANNEL_ENABLE_Type VRCTR;       /* 0x18 */
    R_SCU_DVC_VRPDR_Type          VRPDR;       /* 0x1C */
    R_SCU_DVC_VRDBR_Type          VRDBR;       /* 0x20 */
    R_SCU_DVC_VRWTR_Type          VRWTR;       /* 0x24 */
    R_SCU_DVC_VOL_Type            VOL[8];      /* 0x28..0x44 */
    R_SCU_DVC_DVUER_Type          DVUER;       /* 0x48 */
    R_SCU_DVC_DVUSR_Type          DVUSR;       /* 0x4C */
    R_SCU_DVC_DVIER_Type          DVIER;       /* 0x50 */
    R_SCU_DVC_DVUCR2_Type         DVUCR2;      /* 0x54 */
    __IM uint32_t RESERVED_058[106];           /* 0x58..0x1FF */
} R_SCU_SRC_DVC_Type;                         /* Size 0x200 */

/*==============================================================================
 * SRC block layout: one 0x1000-byte slot per SRC
 *============================================================================*/

typedef struct
{
    R_SCU_BUSIF_MODE_Type        in_BUSIF_MODE;   /* 0x000 */
    R_SCU_BUSIF_MODE_Type        out_BUSIF_MODE;  /* 0x004 */
    R_SCU_BUSIF_DALIGN_Type      BUSIF_DALIGN;    /* 0x008 */
    R_SCU_SRC_MODE_Type          MODE;            /* 0x00C */
    R_SCU_SRC_CONTROL_Type       CONTROL;         /* 0x010 */

    __IM uint32_t RESERVED_014[109];              /* 0x014..0x1C7 */

    R_SCU_SRC_STATUS_Type        STATUS0;         /* 0x1C8 */
    R_SCU_SRC_INT_ENABLE_Type    INT_ENABLE0;     /* 0x1CC */
    R_SCU_SRC_STATUS_Type        STATUS1;         /* 0x1D0 */
    R_SCU_SRC_INT_ENABLE_Type    INT_ENABLE1;     /* 0x1D4 */

    __IM uint32_t RESERVED_1D8[10];               /* 0x1D8..0x1FF */

    R_SCU_SWRSR_Type             SWRSR;           /* 0x200 */
    R_SCU_INIT_Type              SRCIR;           /* 0x204 */

    __IM uint32_t RESERVED_208[3];                /* 0x208..0x213 */

    R_SCU_ADINR_Type             ADINR;           /* 0x214 */
    __IM uint32_t                RESERVED_218;    /* 0x218 */
    R_SCU_SRC_IFSCR_Type         IFSCR;           /* 0x21C */
    R_SCU_SRC_IFSVR_Type         IFSVR;           /* 0x220 */
    R_SCU_SRC_SRCCR_Type         SRCCR;           /* 0x224 */
    __IM uint32_t                RESERVED_228;    /* 0x228 */
    R_SCU_SRC_BSDSR_Type         BSDSR;           /* 0x22C */

    __IM uint32_t RESERVED_230[2];                /* 0x230..0x237 */

    R_SCU_SRC_BSISR_Type         BSISR;           /* 0x238 */

    __IM uint32_t RESERVED_23C[49];               /* 0x23C..0x2FF */

    R_SCU_TIMSEL_Type            IN_TIMSEL;       /* 0x300 */
    R_SCU_TIMSEL_Type            OUT_TIMSEL;      /* 0x304 */

    __IM uint32_t RESERVED_308[702];              /* 0x308..0xDFF */

    R_SCU_SRC_DVC_Type           DVC;             /* 0xE00..0xFFF */
} R_SCU_SRC_Type;                                /* Size 0x1000 */

/*==============================================================================
 * CMD register types
 *============================================================================*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t cmdin_ctu0 : 4;
        __IOM uint32_t cmdin_ctu1 : 4;
        __IOM uint32_t cmdin_ctu2 : 4;
        __IOM uint32_t cmdin_ctu3 : 4;
        __IOM uint32_t cmd_case   : 3;
        uint32_t                   : 5;
        __IOM uint32_t synco_src  : 4;
        __IOM uint32_t synco_en   : 1;
        uint32_t                   : 3;
    } b;
} R_SCU_CMD_ROUTE_SELECT_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        uint32_t                  : 4;
        __IOM uint32_t start_out : 1;
        uint32_t                  : 27;
    } b;
} R_SCU_CMD_CONTROL_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        uint32_t               : 16;
        __IOM uint32_t overflow : 1;
        uint32_t               : 15;
    } b;
} R_SCU_CMD_SYSTEM_STATUS_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        uint32_t                  : 16;
        __IOM uint32_t overflow_ie : 1;
        uint32_t                  : 15;
    } b;
} R_SCU_CMD_SYSTEM_INT_ENABLE_Type;

/*==============================================================================
 * CTU register types/layout
 *============================================================================*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t SELOT7 : 4;
        __IOM uint32_t SELOT6 : 4;
        __IOM uint32_t SELOT5 : 4;
        __IOM uint32_t SELOT4 : 4;
        __IOM uint32_t SELOT3 : 4;
        __IOM uint32_t SELOT2 : 4;
        __IOM uint32_t SELOT1 : 4;
        __IOM uint32_t SELOT0 : 4;
    } b;
} R_SCU_CTU_CPMDR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t SCMD : 3;
        uint32_t            : 29;
    } b;
} R_SCU_CTU_SCMDR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t fraction : 22;
        __IOM uint32_t integer  : 1;
        __IOM uint32_t sign     : 1;
        uint32_t                 : 8;
    } b;
} R_SCU_CTU_SV_Type;

typedef struct
{
    R_SCU_SWRSR_Type       SWRSR;           /* 0x00 */
    R_SCU_INIT_Type        CTUIR;           /* 0x04 */
    R_SCU_CHNUM_Type       ADINR;           /* 0x08 */
    __IM uint32_t          RESERVED_0C;     /* 0x0C */
    R_SCU_CTU_CPMDR_Type   CPMDR;           /* 0x10 */
    R_SCU_CTU_SCMDR_Type   SCMDR;           /* 0x14 */

    /*
     * Matrix coefficient:
     * SV[row][input_channel], row=0..3, channel=0..7.
     */
    R_SCU_CTU_SV_Type      SV[4][8];        /* 0x18..0x94 */

    __IM uint32_t RESERVED_098[26];         /* 0x98..0xFF */
} R_SCU_CTU_Type;                           /* Size 0x100 */

/*==============================================================================
 * MIX register types/layout
 *============================================================================*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t MIXMODE : 1;
        uint32_t               : 31;
    } b;
} R_SCU_MIX_MIXMR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t MXPDDW : 4;
        uint32_t               : 4;
        __IOM uint32_t MXPDUP : 4;
        uint32_t               : 20;
    } b;
} R_SCU_MIX_MVPDR_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t MIXDB : 10;
        uint32_t              : 22;
    } b;
} R_SCU_MIX_MDB_Type;

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t MIXDBEN : 1;
        uint32_t                : 31;
    } b;
} R_SCU_MIX_MDBER_Type;

typedef union
{
    __IM uint32_t WORD;

    struct
    {
        __IM uint32_t MRPSTS : 2;
        uint32_t              : 30;
    } b;
} R_SCU_MIX_MIXSR_Type;

typedef struct
{
    R_SCU_SWRSR_Type       SWRSR;       /* 0x00 */
    R_SCU_INIT_Type        MIXIR;       /* 0x04 */
    R_SCU_CHNUM_Type       ADINR;       /* 0x08 */
    __IM uint32_t          RESERVED_0C; /* 0x0C */
    R_SCU_MIX_MIXMR_Type   MIXMR;       /* 0x10 */
    R_SCU_MIX_MVPDR_Type   MVPDR;       /* 0x14 */

    union
    {
        R_SCU_MIX_MDB_Type MDB[4];      /* A, B, C, D */
        struct
        {
            R_SCU_MIX_MDB_Type MDBAR;
            R_SCU_MIX_MDB_Type MDBBR;
            R_SCU_MIX_MDB_Type MDBCR;
            R_SCU_MIX_MDB_Type MDBDR;
        };
    };

    R_SCU_MIX_MDBER_Type   MDBER;       /* 0x28 */
    R_SCU_MIX_MIXSR_Type   MIXSR;       /* 0x2C */

    __IM uint32_t RESERVED_030[52];      /* 0x30..0xFF */
} R_SCU_MIX_Type;                        /* Size 0x100 */

/*==============================================================================
 * CMD DVC layout
 *============================================================================*/

typedef struct
{
    R_SCU_SWRSR_Type              SWRSR;       /* 0x00 */
    R_SCU_INIT_Type               DVUIR;       /* 0x04 */
    R_SCU_ADINR_Type              ADINR;       /* 0x08 */
    __IM uint32_t                 RESERVED_0C; /* 0x0C */
    R_SCU_DVC_DVUCR_Type          DVUCR;       /* 0x10 */
    R_SCU_DVC_CHANNEL_ENABLE_Type ZCMCR;       /* 0x14 */
    R_SCU_DVC_CHANNEL_ENABLE_Type VRCTR;       /* 0x18 */
    R_SCU_DVC_VRPDR_Type          VRPDR;       /* 0x1C */
    R_SCU_DVC_VRDBR_Type          VRDBR;       /* 0x20 */
    R_SCU_DVC_VRWTR_Type          VRWTR;       /* 0x24 */
    R_SCU_DVC_VOL_Type            VOL[8];      /* 0x28..0x44 */
    R_SCU_DVC_DVUER_Type          DVUER;       /* 0x48 */
    R_SCU_DVC_DVUSR_Type          DVUSR;       /* 0x4C */
    R_SCU_DVC_DVIER_Type          DVIER;       /* 0x50 */

    __IM uint32_t RESERVED_054[107];           /* 0x54..0x1FF */
} R_SCU_CMD_DVC_Type;                         /* Size 0x200 */

/*==============================================================================
 * CMD 0x1000-byte block
 *
 * CMD0:
 *   SCU + 0xC000
 *   CTU q=0..3 at relative 0x400..0x700
 *   MIX0 at relative 0xD00
 *   DVC0 at relative 0xE00
 *
 * CMD1:
 *   SCU + 0xD000
 *   CTU r=10..13 at relative 0x400..0x700
 *   MIX1 at relative 0xD00
 *   DVC1 at relative 0xE00
 *============================================================================*/

typedef struct
{
    __IM uint32_t RESERVED_000[97];             /* 0x000..0x183 */

    R_SCU_BUSIF_MODE_Type          out_BUSIF_MODE;    /* 0x184 */
    R_SCU_BUSIF_DALIGN_Type        BUSIF_DALIGN;      /* 0x188 */
    R_SCU_CMD_ROUTE_SELECT_Type    ROUTE_SELECT;      /* 0x18C */
    R_SCU_CMD_CONTROL_Type         CONTROL;           /* 0x190 */

    __IM uint32_t RESERVED_194[29];              /* 0x194..0x207 */

    R_SCU_CMD_SYSTEM_STATUS_Type     SYSTEM_STATUS;     /* 0x208 */
    R_SCU_CMD_SYSTEM_INT_ENABLE_Type SYSTEM_INT_ENABLE; /* 0x20C */

    __IM uint32_t RESERVED_210[61];              /* 0x210..0x303 */

    R_SCU_TIMSEL_Type              OUT_TIMSEL;         /* 0x304 */

    __IM uint32_t RESERVED_308[62];              /* 0x308..0x3FF */

    R_SCU_CTU_Type                 CTU[4];              /* 0x400..0x7FF */

    __IM uint32_t RESERVED_800[320];             /* 0x800..0xCFF */

    R_SCU_MIX_Type                 MIX;                 /* 0xD00..0xDFF */
    R_SCU_CMD_DVC_Type             DVC;                 /* 0xE00..0xFFF */
} R_SCU_CMD_Type;                                    /* Size 0x1000 */

/*==============================================================================
 * Complete SCU instance layout
 *============================================================================*/

typedef struct
{
    R_SCU_SRC_Type SRC[10];                /* 0x0000..0x9FFF */

    __IM uint32_t RESERVED_A000[2048];      /* 0xA000..0xBFFF */

    R_SCU_CMD_Type CMD[2];                  /* 0xC000..0xDFFF */
} R_SCU_Type;                               /* Size 0xE000 */

/*------------------------------------------------------------------------------
 * SCU instance pointers
 *----------------------------------------------------------------------------*/

#define R_SCU0    ((R_SCU_Type *) R_SCU0_BASE)
#define R_SCU1    ((R_SCU_Type *) R_SCU1_BASE)

#define R_SCU(instance) \
    ((R_SCU_Type *) (uintptr_t) R_SCU_BASE(instance))

/*==============================================================================
 * Audio-DMAC and Audio-DMACpp data-window access
 *============================================================================*/

#define R_SCU_ADMA_SRC_IN_ADDR(instance, src_id) \
    (R_SCU_ADMA_BASE(instance) + \
     ((uintptr_t) (src_id) * 0x1000UL))

#define R_SCU_ADMA_SRC_OUT_ADDR(instance, src_id) \
    (R_SCU_ADMA_BASE(instance) + 0x10000UL + \
     ((uintptr_t) (src_id) * 0x1000UL))

#define R_SCU_ADMA_CMD_OUT_ADDR(instance, cmd_id) \
    (R_SCU_ADMA_BASE(instance) + 0x20000UL + \
     ((uintptr_t) (cmd_id) * 0x1000UL))

#define R_SCU_PDMA_SRC_IN_ADDR(instance, src_id) \
    (R_SCU_PDMA_BASE(instance) + \
     ((uintptr_t) (src_id) * 0x0400UL))

#define R_SCU_PDMA_SRC_OUT_ADDR(instance, src_id) \
    (R_SCU_PDMA_BASE(instance) + 0x4000UL + \
     ((uintptr_t) (src_id) * 0x0400UL))

#define R_SCU_PDMA_CMD_OUT_ADDR(instance, cmd_id) \
    (R_SCU_PDMA_BASE(instance) + 0x8000UL + \
     ((uintptr_t) (cmd_id) * 0x0400UL))

#define R_SCU_ADMA_SRC_IN(instance, src_id) \
    (*((__OM uint32_t *) (uintptr_t) \
       R_SCU_ADMA_SRC_IN_ADDR((instance), (src_id))))

#define R_SCU_ADMA_SRC_OUT(instance, src_id) \
    (*((__IM uint32_t *) (uintptr_t) \
       R_SCU_ADMA_SRC_OUT_ADDR((instance), (src_id))))

#define R_SCU_ADMA_CMD_OUT(instance, cmd_id) \
    (*((__IM uint32_t *) (uintptr_t) \
       R_SCU_ADMA_CMD_OUT_ADDR((instance), (cmd_id))))

#define R_SCU_PDMA_SRC_IN(instance, src_id) \
    (*((__OM uint32_t *) (uintptr_t) \
       R_SCU_PDMA_SRC_IN_ADDR((instance), (src_id))))

#define R_SCU_PDMA_SRC_OUT(instance, src_id) \
    (*((__IM uint32_t *) (uintptr_t) \
       R_SCU_PDMA_SRC_OUT_ADDR((instance), (src_id))))

#define R_SCU_PDMA_CMD_OUT(instance, cmd_id) \
    (*((__IM uint32_t *) (uintptr_t) \
       R_SCU_PDMA_CMD_OUT_ADDR((instance), (cmd_id))))

/*==============================================================================
 * Audio-DMACpp register layout
 *============================================================================*/

typedef union
{
    __IOM uint32_t WORD;

    struct
    {
        __IOM uint32_t DE  : 1;  /* [0] DMA enable */
        uint32_t            : 15;
        __IOM uint32_t DRS : 7;  /* [22:16] Destination request */
        uint32_t            : 1;
        __IOM uint32_t SRS : 7;  /* [30:24] Source request */
        uint32_t            : 1;
    } b;
} R_AUDIO_DMACPP_PDMACHCR_Type;

/*
 * One Audio-DMACpp channel occupies one 0x1000-byte slot.
 */
typedef struct
{
    __IM uint32_t RESERVED_000[8];       /* 0x000..0x01F */

    __IOM uint32_t PDMASAR;              /* 0x020 */
    __IOM uint32_t PDMADAR;              /* 0x024 */

    __IM uint32_t RESERVED_028;          /* 0x028 */

    R_AUDIO_DMACPP_PDMACHCR_Type PDMACHCR; /* 0x02C */

    __IM uint32_t RESERVED_030[1012];    /* 0x030..0xFFF */
} R_AUDIO_DMACPP_Channel_Type;           /* Size 0x1000 */

typedef struct
{
    R_AUDIO_DMACPP_Channel_Type CHANNEL[29];
} R_AUDIO_DMACPP_Type;

#define R_SCU_DMACPP_SLOT(unit, slot) \
    ((R_AUDIO_DMACPP_Type *) R_SCU_DMACPP_SLOT_BASE((unit), (slot)))

/*==============================================================================
 * SCU bit positions and masks
 *============================================================================*/

/* BUSIF MODE */

#define R_SCU_BUSIF_DMA_Pos                    (0U)
#define R_SCU_BUSIF_DMA_Msk                    (1UL << 0)

#define R_SCU_BUSIF_SHIFT_NUM_Pos              (16U)
#define R_SCU_BUSIF_SHIFT_NUM_Msk              (0xFUL << 16)

#define R_SCU_BUSIF_SHIFT_DIR_Pos              (20U)
#define R_SCU_BUSIF_SHIFT_DIR_Msk              (1UL << 20)

/* DALIGN */

#define R_SCU_DALIGN_PLACE_Pos(place) \
    ((uint32_t) (place) * 4U)

#define R_SCU_DALIGN_PLACE_Msk(place) \
    (0x7UL << R_SCU_DALIGN_PLACE_Pos(place))

#define R_SCU_DALIGN_PLACE_VALUE(place, source) \
    ((((uint32_t) (source)) & 0x7UL) << \
     R_SCU_DALIGN_PLACE_Pos(place))

#define R_SCU_SRC_DALIGN_IDENTITY_8CH          (0x76543210UL)
#define R_SCU_SRC_DALIGN_IDENTITY_2CH          (0x00000010UL)
#define R_SCU_CMD_DALIGN_IDENTITY              (0x76543210UL)

/* SRC MODE */

#define R_SCU_MODE_SRC_Pos                     (0U)
#define R_SCU_MODE_SRC_Msk                     (1UL << 0)

#define R_SCU_MODE_UF_ZERO_Pos                 (16U)
#define R_SCU_MODE_UF_ZERO_Msk                 (1UL << 16)

#define R_SCU_MODE_SYNC_IN_Pos                 (24U)
#define R_SCU_MODE_SYNC_IN_Msk                 (1UL << 24)

#define R_SCU_MODE_SYNC_OUT_Pos                (25U)
#define R_SCU_MODE_SYNC_OUT_Msk                (1UL << 25)

/* SRC CONTROL */

#define R_SCU_CONTROL_START_IN_Pos             (0U)
#define R_SCU_CONTROL_START_IN_Msk             (1UL << 0)

#define R_SCU_CONTROL_START_OUT_Pos            (4U)
#define R_SCU_CONTROL_START_OUT_Msk            (1UL << 4)


/* SRC status */

#define R_SCU_STATUS_UNDERFLOW_Pos             (0U)
#define R_SCU_STATUS_UNDERFLOW_Msk             (1UL << 0)

#define R_SCU_STATUS_OVERFLOW_Pos              (16U)
#define R_SCU_STATUS_OVERFLOW_Msk              (1UL << 16)

#define R_SCU_SRC_STATUS0_INPUT_UF_Msk         (1UL << 0)
#define R_SCU_SRC_STATUS0_OUTPUT_OF_Msk        (1UL << 16)
#define R_SCU_SRC_STATUS1_OUTPUT_UF_Msk        (1UL << 0)
#define R_SCU_SRC_STATUS1_INPUT_OF_Msk         (1UL << 16)

/* Reset / initialization */

#define R_SCU_SWRSR_SWRST_Pos                  (0U)
#define R_SCU_SWRSR_SWRST_Msk                  (1UL << 0)

#define R_SCU_INIT_Pos                         (0U)
#define R_SCU_INIT_Msk                         (1UL << 0)

/* ADINR */

#define R_SCU_ADINR_CHNUM_Pos                  (0U)
#define R_SCU_ADINR_CHNUM_Msk                  (0xFUL << 0)

#define R_SCU_ADINR_OTBL_Pos                   (16U)
#define R_SCU_ADINR_OTBL_Msk                   (0x1FUL << 16)

#define R_SCU_ADINR_OTBL_24BIT                 (0x00U)
#define R_SCU_ADINR_OTBL_22BIT                 (0x02U)
#define R_SCU_ADINR_OTBL_20BIT                 (0x04U)
#define R_SCU_ADINR_OTBL_18BIT                 (0x06U)
#define R_SCU_ADINR_OTBL_16BIT                 (0x08U)
#define R_SCU_ADINR_OTBL_8BIT                  (0x10U)

/* IFSCR */

#define R_SCU_IFSCR_INTIFSEN_Pos               (0U)
#define R_SCU_IFSCR_INTIFSEN_Msk               (1UL << 0)

#define R_SCU_IFSCR_FAST_RESTART_Pos           (16U)
#define R_SCU_IFSCR_FAST_RESTART_Msk           (0xFUL << 16)

#define R_SCU_IFSCR_FAST_STABLE_Pos            (20U)
#define R_SCU_IFSCR_FAST_STABLE_Msk            (0xFUL << 20)

#define R_SCU_IFSCR_FAST_IJC_Pos               (31U)
#define R_SCU_IFSCR_FAST_IJC_Msk               (1UL << 31)

#define R_SCU_IFSCR_FAST_RESTART_FIXED         (0x4U)
#define R_SCU_IFSCR_FAST_STABLE_FIXED          (0x2U)

/* IFSVR */

#define R_SCU_IFSVR_INTIFS_Pos                 (0U)
#define R_SCU_IFSVR_INTIFS_Msk                 (0x0FFFFFFFUL)

/* SRCCR */

#define R_SCU_SRCCR_SRCMD_Pos                  (0U)
#define R_SCU_SRCCR_SRCMD_Msk                  (1UL << 0)

#define R_SCU_SRCCR_FIXED_Msk \
    ((1UL << 16) | (1UL << 12) | (1UL << 8) | (1UL << 4))

/* Buffer sizes */

#define R_SCU_BSDSR_BUFDATA_Pos                (16U)
#define R_SCU_BSDSR_BUFDATA_Msk                (0x7FFUL << 16)

#define R_SCU_BSISR_IJECSIZE_Pos               (0U)
#define R_SCU_BSISR_IJECSIZE_Msk               (0x1FFUL << 0)

#define R_SCU_BSISR_IJECPREC_Pos               (16U)
#define R_SCU_BSISR_IJECPREC_Msk               (0x3FUL << 16)

#define R_SCU_BSISR_IJECPREC_FIXED             (0x10U)

/* Timing select */

#define R_SCU_TIMSEL_DIVRATIO_Pos              (0U)
#define R_SCU_TIMSEL_DIVRATIO_Msk              (0x1FUL << 0)

#define R_SCU_TIMSEL_DIVCLK_Pos                (8U)
#define R_SCU_TIMSEL_DIVCLK_Msk                (0x1FUL << 8)

#define R_SCU_TIMSEL_WS_SEL_Pos                (13U)
#define R_SCU_TIMSEL_WS_SEL_Msk                (1UL << 13)

/* CMD route */

#define R_SCU_CMD_ROUTE_CMDIN0_Pos             (0U)
#define R_SCU_CMD_ROUTE_CMDIN0_Msk             (0xFUL << 0)

#define R_SCU_CMD_ROUTE_CMDIN1_Pos             (4U)
#define R_SCU_CMD_ROUTE_CMDIN1_Msk             (0xFUL << 4)

#define R_SCU_CMD_ROUTE_CMDIN2_Pos             (8U)
#define R_SCU_CMD_ROUTE_CMDIN2_Msk             (0xFUL << 8)

#define R_SCU_CMD_ROUTE_CMDIN3_Pos             (12U)
#define R_SCU_CMD_ROUTE_CMDIN3_Msk             (0xFUL << 12)

#define R_SCU_CMD_ROUTE_CASE_Pos               (16U)
#define R_SCU_CMD_ROUTE_CASE_Msk               (0x7UL << 16)

#define R_SCU_CMD_ROUTE_SYNCO_SRC_Pos          (24U)
#define R_SCU_CMD_ROUTE_SYNCO_SRC_Msk          (0xFUL << 24)

#define R_SCU_CMD_ROUTE_SYNCO_EN_Pos           (28U)
#define R_SCU_CMD_ROUTE_SYNCO_EN_Msk           (1UL << 28)

/* CMD status */

#define R_SCU_CMD_STATUS_OUTPUT_OF_Pos         (16U)
#define R_SCU_CMD_STATUS_OUTPUT_OF_Msk         (1UL << 16)

/* CTU */

#define R_SCU_CTU_SCMDR_SCMD_Pos              (0U)
#define R_SCU_CTU_SCMDR_SCMD_Msk              (0x7UL << 0)

#define R_SCU_CTU_SCMD_NONE                    (0U)
#define R_SCU_CTU_SCMD_ROW0                    (1U)
#define R_SCU_CTU_SCMD_ROW0_TO_1               (2U)
#define R_SCU_CTU_SCMD_ROW0_TO_2               (3U)
#define R_SCU_CTU_SCMD_ROW0_TO_3               (4U)

#define R_SCU_CTU_CPMDR_SELOT_Pos(channel) \
    (28U - ((uint32_t) (channel) * 4U))

#define R_SCU_CTU_CPMDR_SELOT_Msk(channel) \
    (0xFUL << R_SCU_CTU_CPMDR_SELOT_Pos(channel))

#define R_SCU_CTU_SELOT_DEFAULT                (0x0U)
#define R_SCU_CTU_SELOT_INPUT0                 (0x1U)
#define R_SCU_CTU_SELOT_INPUT1                 (0x2U)
#define R_SCU_CTU_SELOT_INPUT2                 (0x3U)
#define R_SCU_CTU_SELOT_INPUT3                 (0x4U)
#define R_SCU_CTU_SELOT_INPUT4                 (0x5U)
#define R_SCU_CTU_SELOT_INPUT5                 (0x6U)
#define R_SCU_CTU_SELOT_INPUT6                 (0x7U)
#define R_SCU_CTU_SELOT_INPUT7                 (0x8U)
#define R_SCU_CTU_SELOT_MATRIX_ROW0            (0x9U)
#define R_SCU_CTU_SELOT_MATRIX_ROW1            (0xAU)
#define R_SCU_CTU_SELOT_MATRIX_ROW2            (0xBU)
#define R_SCU_CTU_SELOT_MATRIX_ROW3            (0xCU)

#define R_SCU_CTU_SV_VALUE_Pos                 (0U)
#define R_SCU_CTU_SV_VALUE_Msk                 (0x00FFFFFFUL)

/* MIX */

#define R_SCU_MIX_MIXMR_MIXMODE_Pos           (0U)
#define R_SCU_MIX_MIXMR_MIXMODE_Msk           (1UL << 0)

#define R_SCU_MIX_MVPDR_MXPDDW_Pos            (0U)
#define R_SCU_MIX_MVPDR_MXPDDW_Msk            (0xFUL << 0)

#define R_SCU_MIX_MVPDR_MXPDUP_Pos            (8U)
#define R_SCU_MIX_MVPDR_MXPDUP_Msk            (0xFUL << 8)

#define R_SCU_MIX_MDB_VALUE_Pos               (0U)
#define R_SCU_MIX_MDB_VALUE_Msk               (0x3FFUL << 0)

#define R_SCU_MIX_MDBER_MIXDBEN_Pos           (0U)
#define R_SCU_MIX_MDBER_MIXDBEN_Msk           (1UL << 0)

#define R_SCU_MIX_MIXSR_MRPSTS_Pos            (0U)
#define R_SCU_MIX_MIXSR_MRPSTS_Msk            (0x3UL << 0)

/* DVC control */

#define R_SCU_DVC_DVUCR_ZCMD_Pos              (0U)
#define R_SCU_DVC_DVUCR_ZCMD_Msk              (1UL << 0)

#define R_SCU_DVC_DVUCR_VRMD_Pos              (4U)
#define R_SCU_DVC_DVUCR_VRMD_Msk              (1UL << 4)

#define R_SCU_DVC_DVUCR_VVMD_Pos              (8U)
#define R_SCU_DVC_DVUCR_VVMD_Msk              (1UL << 8)

#define R_SCU_DVC_CHANNEL_ENABLE_Msk(channel) \
    (1UL << (uint32_t) (channel))

#define R_SCU_DVC_CHANNEL_ALL_Msk             (0xFFUL)

/* DVC ramp */

#define R_SCU_DVC_VRPDR_VRPDDW_Pos            (0U)
#define R_SCU_DVC_VRPDR_VRPDDW_Msk            (0x1FUL << 0)

#define R_SCU_DVC_VRPDR_VRPDUP_Pos            (8U)
#define R_SCU_DVC_VRPDR_VRPDUP_Msk            (0x1FUL << 8)

#define R_SCU_DVC_VRDBR_VRDB_Pos              (0U)
#define R_SCU_DVC_VRDBR_VRDB_Msk              (0x3FFUL << 0)

#define R_SCU_DVC_VRWTR_VRWT_Pos              (0U)
#define R_SCU_DVC_VRWTR_VRWT_Msk              (0x00FFFFFFUL)

/* DVC volume */

#define R_SCU_DVC_VOL_VALUE_Pos               (0U)
#define R_SCU_DVC_VOL_VALUE_Msk               (0x007FFFFFUL)

#define R_SCU_DVC_VOL_SIGN_Pos                (23U)
#define R_SCU_DVC_VOL_SIGN_Msk                (1UL << 23)

#define R_SCU_DVC_VOL_MUTE                    (0x00000000UL)
#define R_SCU_DVC_VOL_0DB                     (0x00100000UL)
#define R_SCU_DVC_VOL_MAX                     (0x007FFFFFUL)

/* DVC enable/bypass */

#define R_SCU_DVC_DVUER_DVCEN_Pos            (0U)
#define R_SCU_DVC_DVUER_DVCEN_Msk            (1UL << 0)

#define R_SCU_DVC_DVUCR2_BYPASS_Pos          (0U)
#define R_SCU_DVC_DVUCR2_BYPASS_Msk          (1UL << 0)

/* DVC status */

#define R_SCU_DVC_DVUSR_VRSTS_Pos            (0U)
#define R_SCU_DVC_DVUSR_VRSTS_Msk            (0x7UL << 0)

#define R_SCU_DVC_DVUSR_VRSTS_MUTE_Msk       (1UL << 3)
#define R_SCU_DVC_DVUSR_VRSTS_LEVEL_Msk      (1UL << 4)

#define R_SCU_DVC_DVUSR_ZSTS_Pos(channel) \
    (16U + (uint32_t) (channel))

#define R_SCU_DVC_DVUSR_ZSTS_CH_Msk(channel) \
    (1UL << R_SCU_DVC_DVUSR_ZSTS_Pos(channel))

#define R_SCU_DVC_DVUSR_ALLZSTS_Msk          (1UL << 24)

/* SRC STATUS0 implemented bits. */
#define R_SCU_SRC_STATUS0_VALID_Msk          \
    (R_SCU_SRC_STATUS0_OUTPUT_OF_Msk |       \
     R_SCU_SRC_STATUS0_INPUT_UF_Msk)

/* SRC STATUS1 implemented bits. */
#define R_SCU_SRC_STATUS1_VALID_Msk          \
    (R_SCU_SRC_STATUS1_INPUT_OF_Msk |        \
     R_SCU_SRC_STATUS1_OUTPUT_UF_Msk)

/* CMD SYSTEM_STATUS implemented bits. */
#define R_SCU_CMD_SYSTEM_STATUS_VALID_Msk    \
    (R_SCU_CMD_STATUS_OUTPUT_OF_Msk)

/*
 * DVC DVUSR implemented bits:
 * [24]    ALLZSTS
 * [23:16] ZSTS[7:0]
 * [4]     VRSTS_LEVEL
 * [3]     VRSTS_MUTE
 * [2:0]   VRSTS
 */
#define R_SCU_DVC_DVUSR_ZSTS_Msk             (0x00FF0000UL)
#define R_SCU_DVC_DVUSR_VALID_Msk            \
    (R_SCU_DVC_DVUSR_ALLZSTS_Msk |           \
     R_SCU_DVC_DVUSR_ZSTS_Msk |              \
     R_SCU_DVC_DVUSR_VRSTS_LEVEL_Msk |       \
     R_SCU_DVC_DVUSR_VRSTS_MUTE_Msk |        \
     R_SCU_DVC_DVUSR_VRSTS_Msk)

/*
 * DVC DVIER implemented bits. DVIER enables the interrupt of the matching DVUSR status bit:
 * ZSTS[7:0] and ALLZSTS (zero cross mute), VRSTS_LEVEL and VRSTS_MUTE (volume ramp).
 */
#define R_SCU_DVC_DVIER_ZERO_CROSS_Msk       \
    (R_SCU_DVC_DVUSR_ZSTS_Msk | R_SCU_DVC_DVUSR_ALLZSTS_Msk)
#define R_SCU_DVC_DVIER_RAMP_LEVEL_Msk       (R_SCU_DVC_DVUSR_VRSTS_LEVEL_Msk)
#define R_SCU_DVC_DVIER_RAMP_MUTE_Msk        (R_SCU_DVC_DVUSR_VRSTS_MUTE_Msk)
#define R_SCU_DVC_DVIER_VALID_Msk            \
    (R_SCU_DVC_DVIER_ZERO_CROSS_Msk |        \
     R_SCU_DVC_DVIER_RAMP_LEVEL_Msk |        \
     R_SCU_DVC_DVIER_RAMP_MUTE_Msk)

/* MIX MIXSR implemented bits. */
#define R_SCU_MIX_MIXSR_VALID_Msk            \
    (R_SCU_MIX_MIXSR_MRPSTS_Msk)

#ifdef __cplusplus
}
#endif

#endif                                 /* R8A78000_H */
