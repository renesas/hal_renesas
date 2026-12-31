# SPDX-License-Identifier: Apache-2.0

add_subdirectory(rh850_cfg)
add_subdirectory(rh850-core)

zephyr_include_directories(portable)
zephyr_include_directories(portable/inc)

zephyr_library_sources_ifdef(
  CONFIG_CLOCK_CONTROL_RENESAS_RH850_CGC
  portable/src/bsp/rp_bsp_module_standby.c
  portable/src/bsp/rp_bsp_clock_control.c
)

zephyr_library_sources_ifdef(
  CONFIG_COUNTER_RENESAS_RH850_OSTM
  portable/src/bsp/rp_bsp_ecm.c
)

zephyr_library_sources_ifdef(CONFIG_USE_RH850_FSP_CRC
	portable/src/rp_crc/rp_crc.c)

zephyr_library_sources_ifdef(CONFIG_USE_RH850_FSP_ETHER_ETNF
	portable/src/rp_ether_t1s/rp_ether_t1s.c
)

zephyr_library_sources_ifdef(CONFIG_USE_RH850_FSP_ETHER_ETND
	portable/src/rp_ether_tsn/rp_ether_tsn.c
)

# PSI5
zephyr_library_sources_ifdef(CONFIG_USE_RH850_FSP_PSI5
	portable/src/rp_psi5/rp_psi5.c
)

zephyr_library_sources_ifdef(CONFIG_USE_RH850_FSP_RLIN3_LIN
	portable/src/rp_rlin3_lin/rp_rlin3_lin.c
)
