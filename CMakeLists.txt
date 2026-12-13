# =============================================================================
#  spd_mcu - C++17 port of Shattered Pixel Dungeon 4.0.3 to RP2350
# =============================================================================
#  Two targets:
#    spd_pc     - SDL2 desktop build (Windows/Linux dev)
#    spd_pico   - RP2350 build (pico-sdk + arm-none-eabi)
#  See docs/BUILD.md for the exact command lines.
# =============================================================================

cmake_minimum_required(VERSION 3.20)

project(spd_mcu
    VERSION 4.0.3
    DESCRIPTION "Shattered Pixel Dungeon 4.0.3 ported to C++17 / RP2350"
    LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(spd_options)   # options, C++17, warnings, float-determinism guards
include(spd_core)      # spd_core: engine + game, platform independent
include(spd_pc)        # spd_pc:   SDL2 desktop target
include(spd_pico)      # spd_pico: RP2350 target (config-only when SDK absent)
include(spd_tests)     # auto-registered ctest binaries

message(STATUS "----------------------------------------------------------")
message(STATUS " spd_mcu ${PROJECT_VERSION}  [${CMAKE_BUILD_TYPE}]")
message(STATUS "   compiler      : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "   spd_pc        : ${SPD_PC_STATUS}")
message(STATUS "   spd_pico      : ${SPD_PICO_STATUS}")
message(STATUS "   tests         : ${SPD_TEST_COUNT} registered")
message(STATUS "----------------------------------------------------------")
