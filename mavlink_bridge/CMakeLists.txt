cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(mavlink_bridge)

# Include all necessary header directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/c_library_v2
    ${CMAKE_CURRENT_SOURCE_DIR}/src          # for mavlink_bridge.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/bms      # for BMS headers
)

target_sources(app PRIVATE
    src/main.c
    src/pid.c
    src/motor.c
    src/telemetry.c
    src/fc.c
    src/state_machine.c
    src/mavlink.c
    src/reference.c
    # BMS modules
    src/bms/bms.c
    src/bms/ina219.c
)

target_compile_options(app PRIVATE -Wno-address-of-packed-member)
