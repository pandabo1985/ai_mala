# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

# Disable Kconfig warnings as errors
set(KCONFIG_WARN_UNDEF n)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(23ab_firmware)

target_sources(app PRIVATE
    src/main.c
    src/board/board_config.c
    src/drivers/drv_log.c
    src/drivers/drv_led_strip.c
    src/drivers/drv_bmi1720.c
    src/drivers/drv_pdm_mic.c
    src/drivers/drv_fuel_gauge.c
    src/services/light_service.c
    src/services/rms_service.c
    src/services/motion_service.c
    src/services/audio_service.c
    src/services/export_service.c
    src/app/app_state_machine.c
    src/app/board_self_test.c
)

# Add include directories
target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
