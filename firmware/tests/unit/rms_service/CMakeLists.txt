# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_rms_service)

# Add the RMS service source
target_sources(app PRIVATE
    ../../../src/services/rms_service.c
    src/test_rms_service.c
)

# Include directories
target_include_directories(app PRIVATE
    ../../../src/services
)
