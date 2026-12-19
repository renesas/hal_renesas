/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef R_I3C_CFG_H_
 #define R_I3C_CFG_H_
 #ifdef __cplusplus
extern "C" {
 #endif

 #ifndef I3C_CFG_PARAM_CHECKING_ENABLE
  #define I3C_CFG_PARAM_CHECKING_ENABLE       (BSP_CFG_PARAM_CHECKING_ENABLE)
 #endif

 #ifndef I3C_CFG_UNALIGNED_BUFFER_SUPPORT
  #define I3C_CFG_UNALIGNED_BUFFER_SUPPORT    (1)
 #endif

 #ifndef I3C_CFG_MASTER_SUPPORT
  #if defined(CONFIG_I3C_CONTROLLER)
   #define I3C_CFG_MASTER_SUPPORT             (1)
  #else
   #define I3C_CFG_MASTER_SUPPORT             (0)
  #endif
 #endif

 #ifndef I3C_CFG_SLAVE_SUPPORT
  #if defined(CONFIG_I3C_TARGET)
   #define I3C_CFG_SLAVE_SUPPORT              (1)
  #else
   #define I3C_CFG_SLAVE_SUPPORT              (0)
  #endif
 #endif

 #ifndef I3C_CFG_TRANSFER_ENABLE
  #define I3C_CFG_TRANSFER_ENABLE             (0)
 #endif

 #ifndef I3C_TCLK
  #define I3C_TCLK                            200000000
 #endif

 #ifdef __cplusplus
}
 #endif
#endif                                 /* R_I3C_CFG_H_ */
