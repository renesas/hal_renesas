# SPDX-License-Identifier: Apache-2.0

zephyr_include_directories(drv/inc)

if(CONFIG_USE_RCARSOC_DRV_DMAC)
	file(GLOB rcarsoc_drv_dmac_srcs
			"drv/src/dmac/dmac_ctrl.c"
			"drv/src/dmac/dmac_reg.c"
			"drv/src/dmac/rdmac_ctrl.c"
			"drv/src/dmac/sysdmac_ctrl.c")
	zephyr_library_sources(${rcarsoc_drv_dmac_srcs})
	zephyr_include_directories(drv/src/dmac)
	zephyr_include_directories(drv/inc/dmac)
endif()

if(CONFIG_USE_RCARSOC_DRV_MFIS)
	file(GLOB rcarsoc_drv_mfis_srcs
			"drv/src/mfis/mfis.c")
	zephyr_library_sources(${rcarsoc_drv_mfis_srcs})
	zephyr_include_directories(drv/src/mfis)
	zephyr_include_directories(drv/inc/mfis)
endif()

if(CONFIG_USE_RCARSOC_DRV_WATCHDOG)
	zephyr_include_directories(drv/inc/watchdog)
endif()

if(CONFIG_USE_RCARSOC_DRV_OSTM
   OR CONFIG_USE_RCARSOC_DRV_ECM
   OR CONFIG_USE_RCARSOC_DRV_TAUD
   OR CONFIG_USE_RCARSOC_DRV_CRC
   OR CONFIG_USE_RCARSOC_DRV_SCU)
	zephyr_library_sources(
		fsp/src/bsp/mcu/all/bsp_delay.c
		fsp/src/bsp/mcu/all/bsp_irq.c)

	zephyr_include_directories(
		fsp/inc
		fsp/inc/api
		fsp/inc/instances
		fsp/src/bsp/mcu/all
		fsp/src/bsp/mcu/x5h
		fsp/src/bsp/rcarsoc/Device/RENESAS/Include)

	zephyr_include_directories_ifdef(CONFIG_SOC_R8A78000_R52
		fsp/src/bsp/mcu/x5h/r8a78000)

	zephyr_library_sources(fsp/src/bsp/mcu/all/bsp_irq.c)
endif()

if(CONFIG_USE_RCARSOC_DRV_UCIE)
	zephyr_library_sources(drv/src/ucie/uciedrv.c)
	zephyr_include_directories(drv/src/ucie)
	# UCIe PHY version of the chip, selects the rcar_ucie_vXXX register headers
	zephyr_library_compile_definitions_ifdef(CONFIG_SOC_R8A78000_R52 RCAR_UCIE_V100)
endif()

zephyr_library_sources_ifdef(CONFIG_USE_RCARSOC_DRV_OSTM fsp/src/r_ostm/r_ostm.c)
zephyr_library_sources_ifdef(CONFIG_USE_RCARSOC_DRV_ECM fsp/src/r_ecm/r_ecm.c)
zephyr_library_sources_ifdef(CONFIG_USE_RCARSOC_DRV_TAUD fsp/src/r_taud/r_taud.c)
zephyr_library_sources_ifdef(CONFIG_USE_RCARSOC_DRV_CRC fsp/src/r_crc/r_crc.c)
zephyr_library_sources_ifdef(CONFIG_USE_RCARSOC_DRV_SCU fsp/src/r_scu/r_scu.c)
