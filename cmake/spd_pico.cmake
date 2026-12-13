# spd_pico - the RP2350 target.
#
# Contract: this file MUST configure cleanly when PICO_SDK_PATH is unset, so
# that a developer on a machine without the SDK (and without arm-none-eabi-gcc)
# can still configure, build and test the whole PC side. When the SDK *is*
# present we import it and build a real firmware image.
#
# SDK bootstrap (one-time, developer machine):
#   git submodule add https://github.com/raspberrypi/pico-sdk third_party/pico-sdk
#   (CI does this automatically; see .github/workflows/pico.yml)

include_guard(GLOBAL)

set(SPD_PICO_STATUS "disabled")

if(NOT SPD_PICO)
    set(SPD_PICO_STATUS "disabled (-DSPD_PICO=OFF)")
    return()
endif()

set(SPD_PICO_BOARD "pico2" CACHE STRING "Pico SDK board (pico2 = RP2350)")
set(SPD_PICO_PLATFORM "rp2350" CACHE STRING "Pico SDK platform")

# Resolve the SDK: explicit variable, environment, or the vendored submodule.
if(NOT PICO_SDK_PATH AND DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
if(NOT PICO_SDK_PATH AND EXISTS
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pico-sdk/pico_sdk_init.cmake")
    set(PICO_SDK_PATH
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pico-sdk")
endif()

# ---- Branch A: no SDK -> configure-clean placeholder ----------------------
if(NOT PICO_SDK_PATH)
    message(STATUS " spd_pico: PICO_SDK_PATH unset - target is config-only")
    message(STATUS " spd_pico: to build firmware set PICO_SDK_PATH or init "
                   "third_party/pico-sdk")
    # A custom target so that `cmake --build . --target spd_pico` gives a
    # readable message instead of "unknown target".
    add_custom_target(spd_pico
        COMMAND ${CMAKE_COMMAND} -E echo
            "spd_pico is config-only: set PICO_SDK_PATH to a pico-sdk checkout."
        VERBATIM)
    set(SPD_PICO_STATUS "config-only (PICO_SDK_PATH unset)")
    return()
endif()

if(NOT EXISTS "${PICO_SDK_PATH}/pico_sdk_init.cmake")
    message(FATAL_ERROR
        "PICO_SDK_PATH='${PICO_SDK_PATH}' does not contain "
        "pico_sdk_init.cmake - it is not a pico-sdk checkout.")
endif()

# pico_sdk_init() sets the toolchain for the WHOLE build tree, so spd_pc cannot
# be built in the same tree as the firmware. Say so loudly instead of failing
# later with a confusing ARM/x86 linker error.
if(SPD_PC)
    message(WARNING
        "SPD_PC and a resolved PICO_SDK_PATH are both set. pico_sdk_init() "
        "replaces the toolchain for the entire build tree, so spd_pc would be "
        "cross-compiled for ARM and fail. Configure the desktop target with "
        "-DSPD_PICO=OFF (or unset PICO_SDK_PATH) in a separate build dir.")
endif()

# ---- Branch B: SDK present -> real firmware -------------------------------
include("${PICO_SDK_PATH}/pico_sdk_init.cmake")
message(STATUS " spd_pico: using pico-sdk at ${PICO_SDK_PATH}")

set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "" FORCE)
set(PICO_PLATFORM "${SPD_PICO_PLATFORM}" CACHE STRING "" FORCE)

pico_sdk_init()

add_executable(spd_pico
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main_pico.cpp")

file(GLOB_RECURSE _pico_hal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/rp2350/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/rp2350/*.c")
if(_pico_hal)
    target_sources(spd_pico PRIVATE ${_pico_hal})
endif()

target_link_libraries(spd_pico PRIVATE spd::core pico_stdlib hardware_clocks hardware_timer)
spd_common_target(spd_pico)

# Size-first optimisation for the whole core on the target. spd_options.cmake
# sets Release to -O2 for the PC (plenty of RAM); on the RP2350 flash is 4 MB
# and RAM 520 KB, so everything the firmware links must be -Os. GCC/Clang take
# the last -O, so -Os here overrides -O2 from the config flags.
target_compile_options(spd_core PRIVATE
    $<$<CONFIG:Release>:-Os>
    $<$<CONFIG:Debug>:-Og>)

# Embedded hardening: no exceptions, no RTTI, no heap surprises.
#
# IMPORTANT: these go on spd_core PUBLIC, not just on the executable. The
# engine lives in spd_core, so putting -fno-exceptions only on spd_pico would
# leave every engine translation unit still using exceptions on the target -
# the exact thing this port must not do. PUBLIC also means any target linked
# into the firmware inherits it.
target_compile_options(spd_core PUBLIC
    -fno-exceptions -fno-rtti
    -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fno-threadsafe-statics)      # no __cxa_guard_acquire at runtime
target_compile_definitions(spd_core PUBLIC SPD_NO_EXCEPTIONS=1)

target_compile_options(spd_pico PRIVATE
    -ffunction-sections -fdata-sections
    $<$<CONFIG:Release>:-Os>     # size first; -Os, never -Ofast
    -fno-fast-math -ffp-contract=off)
target_link_options(spd_pico PRIVATE
    -Wl,--gc-sections
    -Wl,--print-memory-usage)
target_compile_definitions(spd_pico PRIVATE
    SPD_NO_EXCEPTIONS=1
    SPD_TARGET_PICO=1
    PICO_RP2350=1)

# The SDK owns the final link (uf2 generation, linker script, boot2).
pico_add_extra_outputs(spd_pico)

set(SPD_PICO_STATUS
    "${SPD_PICO_BOARD} -> ${CMAKE_BINARY_DIR}/spd_pico.uf2")
message(STATUS " spd_pico: ${SPD_PICO_BOARD} (${SPD_PICO_PLATFORM})")
