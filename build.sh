#!/bin/bash
# 23AB Firmware Build Script for nRF54L15

# 设置环境变量
export ZEPHYR_BASE=/opt/nordic/ncs/v2.8.0/zephyr
export BOARD_ROOT=/Users/panda/2026_ai_pra/ai_mala/firmware
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local

# 构建固件
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware "$@"
