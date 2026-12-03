# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(stm32_actuator)

target_sources(app PRIVATE
    src/main.c
    src/mavlink.c
    src/motor.c
)

target_include_directories(app PRIVATE
    c_library_v2
)
