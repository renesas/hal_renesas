# SPDX-License-Identifier: Apache-2.0

zephyr_include_directories(fsp_cfg)
zephyr_include_directories(fsp_cfg/bsp)
zephyr_include_directories_ifdef(CONFIG_SOC_R8A78000_R52
	fsp_cfg/bsp/x5h/r8a78000)
