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

# ---- finalize: the platform, now that the toolchain is known ---------------
# PICO_PLATFORM is normally set from PICO_BOARD inside pico_sdk_init(), but the
# toolchain file needs it earlier to pick the right float ABI (RP2350 has a
# single-precision FPU only). Set it explicitly, defaulting to rp2350.
if(NOT PICO_PLATFORM)
    if(NOT SPD_PICO_PLATFORM)
        set(SPD_PICO_PLATFORM "rp2350")
    endif()
    set(PICO_PLATFORM "${SPD_PICO_PLATFORM}" CACHE STRING "Pico platform" FORCE)
endif()
if(NOT PICO_BOARD)
    if(NOT SPD_PICO_BOARD)
        set(SPD_PICO_BOARD "pico2")
    endif()
    set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "Pico board" FORCE)
endif()
message(STATUS " spd_pico: PICO_BOARD=${PICO_BOARD} PICO_PLATFORM=${PICO_PLATFORM}")
