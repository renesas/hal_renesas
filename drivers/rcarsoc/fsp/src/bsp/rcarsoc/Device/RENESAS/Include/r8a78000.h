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
#define R_OSTM0_BASE    (0x1C060000UL)     /*!< OSTM channel 0 base */
#define R_OSTM1_BASE    (0x1C061000UL)     /*!< OSTM channel 1 base */
#define R_OSTM2_BASE    (0x1C062000UL)     /*!< OSTM channel 2 base */
#define R_OSTM3_BASE    (0x1C063000UL)     /*!< OSTM channel 3 base */
#define R_OSTM4_BASE    (0x1C064000UL)     /*!< OSTM channel 4 base */
#define R_OSTM5_BASE    (0x1C065000UL)     /*!< OSTM channel 5 base */
#define R_ECM0_BASE     (0x189A0000UL)     /*!< ECM base */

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
 * Bitfield masks
 **********************************************************************************************************************/
#define R_OSTMn_OSTMnCTL_OSTMnMD0_Msk    (0x01UL)
#define R_OSTMn_OSTMnCTL_OSTMnMD1_Msk    (0x02UL)
#define R_OSTMn_OSTMnCTL_OSTMnMD2_Msk    (0x04UL)
#define R_OSTMn_OSTMnCTL_OSTMnIE_Msk     (0x80UL)

#define R_ECM0_SAFCTLR_DBGEN_Msk              (0x80000000UL)
#define R_ECM0_SAFCTLR_REGSEL_Msk             (0x0000003FUL)

#ifdef __cplusplus
}
#endif

#endif                                 /* R8A78000_H */
