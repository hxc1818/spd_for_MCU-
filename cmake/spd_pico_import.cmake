# spd_pico_import - the part of the RP2350 setup that MUST run before
# project().
#
# Why this file exists separately: pico-sdk works by setting CMAKE_TOOLCHAIN_FILE
# to the ARM GCC toolchain *before* the first project() call, which is why every
# pico-examples CMakeLists starts with `include(pico_sdk_import.cmake)` and only
# then calls project(). Doing it after project() (as an ordinary module include)
# silently keeps the host compiler and produces confusing ARM/x86 link errors.
#
# So: include(spd_pico_import) goes BEFORE project() in the top-level file, and
# cmake/spd_pico.cmake (which calls pico_sdk_init() and defines the target) goes
# after it.
#
# Contract: this file never fails when the SDK is absent. It only sets
# SPD_PICO_SDK_PATH / SPD_PICO_SDK_FOUND so the post-project module can decide
# whether to build firmware or a config-only placeholder.

include_guard(GLOBAL)

set(SPD_PICO_SDK_FOUND FALSE)
set(SPD_PICO_SDK_PATH "")

if(NOT SPD_PICO)
    return()
endif()

# ---- resolve the SDK: cache variable, environment, vendored submodule ------
if(NOT PICO_SDK_PATH AND DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
if(NOT PICO_SDK_PATH AND EXISTS
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pico-sdk/pico_sdk_init.cmake")
    set(PICO_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pico-sdk")
endif()

if(NOT PICO_SDK_PATH)
    message(STATUS " spd_pico: PICO_SDK_PATH unset - target will be config-only")
    return()
endif()

# A path that is set but wrong is a real error; a path that is absent is not.
if(NOT EXISTS "${PICO_SDK_PATH}/pico_sdk_init.cmake")
    message(FATAL_ERROR
        "PICO_SDK_PATH='${PICO_SDK_PATH}' does not contain "
        "pico_sdk_init.cmake - it is not a pico-sdk checkout.")
endif()

set(SPD_PICO_SDK_PATH "${PICO_SDK_PATH}")
set(SPD_PICO_SDK_FOUND TRUE)

# ---- platform: settle it BEFORE the SDK import ----------------------------
# pico_sdk_init.cmake (included by the import below) resolves PICO_PLATFORM
# immediately and caches it, and src/CMakeLists.txt later derives
#   PICO_PLATFORM_CMAKE_FILE = ${PICO_PLATFORM_CMAKE_DIR}/${PICO_PLATFORM}.cmake
# from whatever PICO_PLATFORM says at that moment. The value therefore has to
# be concrete before the import, and nothing may rewrite it afterwards.
#
# "rp2350" is a family name, not a platform: it has no src/rp2350.cmake (the
# real files are rp2350-arm-s.cmake and rp2350-riscv.cmake). pico-sdk 2.1.0
# expands it to PICO_DEFAULT_RP2350_PLATFORM ("rp2350-arm-s" by default) inside
# its preload. Doing the same expansion here means the SDK, this cache and the
# platform CMake file all name the same thing - which is what stops a relative
# or absolute <sdk>/src/rp2350.cmake from ever being requested.
#
# Precedence follows the SDK: an explicit PICO_PLATFORM (cache or environment)
# wins over SPD_PICO_PLATFORM, which wins over the default.
if(NOT PICO_PLATFORM AND DEFINED ENV{PICO_PLATFORM})
    set(PICO_PLATFORM "$ENV{PICO_PLATFORM}")
endif()
if(NOT PICO_PLATFORM)
    if(NOT SPD_PICO_PLATFORM)
        set(SPD_PICO_PLATFORM "rp2350")
    endif()
    set(PICO_PLATFORM "${SPD_PICO_PLATFORM}")
endif()

if(PICO_PLATFORM STREQUAL "rp2350")
    if(NOT PICO_DEFAULT_RP2350_PLATFORM)
        if(DEFINED ENV{PICO_DEFAULT_RP2350_PLATFORM})
            set(PICO_DEFAULT_RP2350_PLATFORM
                "$ENV{PICO_DEFAULT_RP2350_PLATFORM}")
        else()
            set(PICO_DEFAULT_RP2350_PLATFORM "rp2350-arm-s")
        endif()
    endif()
    message(STATUS " spd_pico: PICO_PLATFORM 'rp2350' -> "
        "'${PICO_DEFAULT_RP2350_PLATFORM}' (family name expanded)")
    set(PICO_PLATFORM "${PICO_DEFAULT_RP2350_PLATFORM}")
endif()

# One concrete value, in both variables and in the cache, so no later module
# can re-derive a different one from a stale variable.
set(PICO_PLATFORM "${PICO_PLATFORM}" CACHE STRING "Pico platform" FORCE)
set(SPD_PICO_PLATFORM "${PICO_PLATFORM}" CACHE STRING
    "Pico platform, concrete (e.g. rp2350-arm-s)" FORCE)

# ---- stale platform-file guard -------------------------------------------
# pico-sdk's src/CMakeLists.txt does
#   set(PICO_PLATFORM_CMAKE_FILE "${PICO_PLATFORM_CMAKE_FILE}" CACHE INTERNAL "")
# and only fills the variable in `if (NOT PICO_PLATFORM_CMAKE_FILE)`. A path
# cached for one platform is therefore reused verbatim on every later
# configure, even after PICO_PLATFORM changed - and because the cache is
# INTERNAL, the only way out is deleting the build directory. When it names
# <sdk>/src/rp2350.cmake, a file that does not exist, configure dies with
# "PICO_PLATFORM_CMAKE_FILE does not exist" and the broken path survives the
# retry, so the next attempt fails identically.
#
# Clear the cached path when the file is gone, or when it was auto-derived for
# this platform directory but names a different platform. A file the user
# pointed at deliberately, outside that directory, is left alone: that is the
# SDK's documented override for custom platforms.
if(PICO_PLATFORM_CMAKE_FILE)
    set(_spd_platform_dir "${PICO_PLATFORM_CMAKE_DIR}")
    if(NOT _spd_platform_dir)
        set(_spd_platform_dir "${SPD_PICO_SDK_PATH}/src")
    endif()
    get_filename_component(_spd_platform_dir "${_spd_platform_dir}" ABSOLUTE)
    get_filename_component(_spd_cached_dir "${PICO_PLATFORM_CMAKE_FILE}"
        DIRECTORY)
    get_filename_component(_spd_cached_dir "${_spd_cached_dir}" ABSOLUTE)
    get_filename_component(_spd_cached_name "${PICO_PLATFORM_CMAKE_FILE}" NAME)

    set(_spd_cached_is_stale FALSE)
    if(NOT EXISTS "${PICO_PLATFORM_CMAKE_FILE}")
        set(_spd_cached_is_stale TRUE)
    elseif("${_spd_cached_dir}" STREQUAL "${_spd_platform_dir}"
            AND NOT "${_spd_cached_name}" STREQUAL "${PICO_PLATFORM}.cmake")
        set(_spd_cached_is_stale TRUE)
    endif()

    if(_spd_cached_is_stale)
        message(STATUS
            " spd_pico: dropping cached PICO_PLATFORM_CMAKE_FILE="
            "'${PICO_PLATFORM_CMAKE_FILE}' (PICO_PLATFORM=${PICO_PLATFORM})")
        unset(PICO_PLATFORM_CMAKE_FILE CACHE)
        unset(PICO_PLATFORM_CMAKE_FILE)
    endif()

    unset(_spd_cached_is_stale)
    unset(_spd_platform_dir)
    unset(_spd_cached_dir)
    unset(_spd_cached_name)
endif()

# pico_sdk_import.cmake is what actually selects the toolchain. It moved around
# between SDK generations, so look in both documented places.
set(_spd_import "")
foreach(_cand
        "${PICO_SDK_PATH}/external/pico_sdk_import.cmake"
        "${PICO_SDK_PATH}/pico_sdk_init.cmake")
    if(EXISTS "${_cand}")
        set(_spd_import "${_cand}")
        break()
    endif()
endforeach()

if(NOT _spd_import)
    message(FATAL_ERROR
        "pico-sdk at '${PICO_SDK_PATH}' has neither "
        "external/pico_sdk_import.cmake nor pico_sdk_init.cmake.")
endif()

# --------------------------------------------------- one-toolchain rule ----
# The ARM toolchain replaces the compiler for the whole build tree, so the
# desktop target cannot live in the same tree as the firmware. Fail here, before
# project() picks a compiler, with an actionable message.
if(SPD_PC)
    message(FATAL_ERROR
        "Cannot build spd_pc and spd_pico in one build tree.\n"
        "  PICO_SDK_PATH resolves to '${PICO_SDK_PATH}', which switches the "
        "whole tree to the ARM cross compiler; spd_pc would then be compiled "
        "for ARM and fail.\n"
        "  Fix: configure the desktop target separately with -DSPD_PICO=OFF "
        "(or -DSPD_PC=OFF for the firmware build). The presets already do "
        "this: `cmake --preset ci-linux` vs `cmake --preset ci-pico`.")
endif()

message(STATUS " spd_pico: importing toolchain from ${_spd_import}")
include("${_spd_import}")
unset(_spd_import)

# ---- finalize: record the platform the SDK actually selected ---------------
# The concrete value was set before the import (see above); this only mirrors
# it back into SPD_PICO_PLATFORM, so the two can never disagree in a status
# line or a downstream check. It is deliberately not conditional on anything
# else: a stale default written here after the preload is exactly how
# PICO_PLATFORM and PICO_PLATFORM_CMAKE_FILE came to disagree.
if(PICO_PLATFORM)
    set(SPD_PICO_PLATFORM "${PICO_PLATFORM}" CACHE STRING
        "Pico platform, concrete (e.g. rp2350-arm-s)" FORCE)
endif()

# ---- board selection ------------------------------------------------------
# Our BOM is RP2350 + 16 MB flash + 8 MB PSRAM, which matches no stock SDK
# board: pico2 assumes 4 MB. boards/spd_rp2350.h inherits the stock pico2
# definition and overrides only the deltas (see that file's header comment).
#
# Escape hatch, deliberately one flag: -DSPD_PICO_BOARD=pico2 uses the stock
# board and accepts 4 MB flash if the custom header ever misbehaves.
set(SPD_PICO_CUSTOM_BOARD ON CACHE BOOL
    "Use boards/spd_rp2350.h (16 MB flash) instead of the SDK's pico2")
set(SPD_PICO_BOARD "pico2" CACHE STRING
    "Pico SDK board; with SPD_PICO_CUSTOM_BOARD=ON this must be the stock name the custom header wraps")

if(SPD_PICO_CUSTOM_BOARD)
    set(_spd_board_dir "${CMAKE_CURRENT_SOURCE_DIR}/boards")
    if(EXISTS "${_spd_board_dir}/spd_rp2350.h")
        # The custom board is named spd_rp2350 and must be *found* first. The
        # SDK appends its own boards dir to this list, so the custom header can
        # still `#include "pico2.h"` and inherit the stock definition.
        list(PREPEND PICO_BOARD_HEADER_DIRS "${_spd_board_dir}")
        set(PICO_BOARD "spd_rp2350" CACHE STRING "Pico board" FORCE)
        message(STATUS " spd_pico: custom board boards/spd_rp2350.h (16 MB flash)")
    else()
        message(WARNING
            "SPD_PICO_CUSTOM_BOARD=ON but boards/spd_rp2350.h is missing; "
            "falling back to the stock '${SPD_PICO_BOARD}' board.")
        set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "Pico board" FORCE)
    endif()
else()
    set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "Pico board" FORCE)
    message(STATUS " spd_pico: stock board '${PICO_BOARD}' (custom board disabled)")
endif()
message(STATUS " spd_pico: PICO_BOARD=${PICO_BOARD} PICO_PLATFORM=${PICO_PLATFORM}")
