# =============================================================================
#  spd_mcu - C++17 port of Shattered Pixel Dungeon 4.0.3 to RP2350
# =============================================================================
#  Two targets:
#    spd_pc     - SDL2 desktop build (Windows/Linux dev)
#    spd_pico   - RP2350 build (pico-sdk + arm-none-eabi)
#  See docs/BUILD.md for the exact command lines.
#
#  ORDERING IS LOAD-BEARING. pico-sdk selects the ARM cross compiler by
#  setting CMAKE_TOOLCHAIN_FILE, which only takes effect before the first
#  project() call. So the SDK import happens between cmake_minimum_required()
#  and project(), exactly like pico-examples does it. Everything else is
#  included afterwards.
#
#  The two targets cannot share a build tree: the ARM toolchain replaces the
#  compiler for the whole tree. Use the presets, which separate them.
#
#  Every cmake/*.cmake module is pulled in with include(), which shares this
#  file's scope, so modules set() plain variables and never PARENT_SCOPE.
#  Include order also matters for targets: spd_tests creates the headless HAL
#  stub target that spd_pc may link against, so it must come first.
# =============================================================================

cmake_minimum_required(VERSION 3.20)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ---- options must exist before the pre-project import reads SPD_PC/SPD_PICO --
include(spd_options)

# ---- pre-project: arm toolchain, if and only if the SDK is present ----------
include(spd_pico_import)

project(spd_mcu
    VERSION 4.0.3
    DESCRIPTION "Shattered Pixel Dungeon 4.0.3 ported to C++17 / RP2350"
    LANGUAGES C CXX)

set(SPD_PC_STATUS   "not configured")
set(SPD_PICO_STATUS "not configured")
set(SPD_TEST_COUNT  0)

include(spd_config)    # float guard + per-config flags (needs real compiler)
include(spd_core)      # spd_core: engine + game, platform independent
include(spd_tests)     # auto-registered ctest binaries + headless HAL stub
include(spd_pc)        # spd_pc:   SDL2 desktop target
include(spd_pico)      # spd_pico: RP2350 target (config-only when SDK absent)

message(STATUS "----------------------------------------------------------")
message(STATUS " spd_mcu ${PROJECT_VERSION}  [${CMAKE_BUILD_TYPE}]")
if(CMAKE_CXX_COMPILER_ID)
    message(STATUS "   compiler      : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()
if(CMAKE_CROSSCOMPILING)
    message(STATUS "   cross compile : ON (${CMAKE_SYSTEM_PROCESSOR})")
endif()
message(STATUS "   spd_pc        : ${SPD_PC_STATUS}")
message(STATUS "   spd_pico      : ${SPD_PICO_STATUS}")
message(STATUS "   tests         : ${SPD_TEST_COUNT} registered")
message(STATUS "----------------------------------------------------------")
