# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_app_state_machine)

# Add the app state machine source
target_sources(app PRIVATE
    ../../../src/app/app_state_machine.c
    ../../../src/app/fake_motion_service.c
    ../../../src/services/light_service.c
    ../../../src/drivers/drv_log.c
    src/stub_app_services.c
    src/stub_led_strip.c
    src/test_app_state_machine.c
)

# Include directories
target_include_directories(app PRIVATE
    ../../../src/app
    ../../../src/services
    ../../../src/drivers
)
