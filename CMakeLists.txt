# =============================================================================
#  spd_mcu - C++17 port of Shattered Pixel Dungeon 4.0.3 to RP2350
# =============================================================================
#  Two targets:
#    spd_pc     - SDL2 desktop build (Windows/Linux dev)
#    spd_pico   - RP2350 build (pico-sdk + arm-none-eabi)
#  See docs/BUILD.md for the exact command lines.
#
#  NOTE: every cmake/*.cmake module is pulled in with include(), which shares
#  this file's scope - so the modules set() plain variables, never PARENT_SCOPE.
#  Include order matters: spd_tests creates the headless HAL stub target that
#  spd_pc may link against, so it must come first.
# =============================================================================

cmake_minimum_required(VERSION 3.20)

project(spd_mcu
    VERSION 4.0.3
    DESCRIPTION "Shattered Pixel Dungeon 4.0.3 ported to C++17 / RP2350"
    LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

set(SPD_PC_STATUS   "not configured")
set(SPD_PICO_STATUS "not configured")
set(SPD_TEST_COUNT  0)

include(spd_options)   # options, C++17, float-determinism guards
include(spd_core)      # spd_core: engine + game, platform independent
include(spd_tests)     # auto-registered ctest binaries + headless HAL stub
include(spd_pc)        # spd_pc:   SDL2 desktop target
include(spd_pico)      # spd_pico: RP2350 target (config-only when SDK absent)

message(STATUS "----------------------------------------------------------")
message(STATUS " spd_mcu ${PROJECT_VERSION}  [${CMAKE_BUILD_TYPE}]")
if(CMAKE_CXX_COMPILER_ID)
    message(STATUS "   compiler      : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()
message(STATUS "   spd_pc        : ${SPD_PC_STATUS}")
message(STATUS "   spd_pico      : ${SPD_PICO_STATUS}")
message(STATUS "   tests         : ${SPD_TEST_COUNT} registered")
message(STATUS "----------------------------------------------------------")

if(SPD_TESTS)
    message(STATUS " ctest: enable_testing() active - use 'ctest --test-dir build'")
endif()
