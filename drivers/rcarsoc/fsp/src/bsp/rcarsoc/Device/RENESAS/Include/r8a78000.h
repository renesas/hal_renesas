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

#ifdef __cplusplus
}
#endif

#endif                                 /* R8A78000_H */
