# spd_pico - the RP2350 target (post-project half).
#
# The toolchain import happens in cmake/spd_pico_import.cmake, which is included
# BEFORE project(). This file only calls pico_sdk_init() and defines the target.
#
# Contract: this file must configure cleanly when the SDK is absent, so that a
# developer without the ARM toolchain can still configure, build and test the
# whole PC side.

include_guard(GLOBAL)

if(NOT SPD_PICO)
    set(SPD_PICO_STATUS "disabled (-DSPD_PICO=OFF)")
    return()
endif()

# ---- Branch A: no SDK -> configure-clean placeholder ----------------------
if(NOT SPD_PICO_SDK_FOUND)
    message(STATUS " spd_pico: PICO_SDK_PATH unset - target is config-only")
    # A real target (not just a message) so `--target spd_pico` works and
    # explains itself instead of failing with "unknown target".
    add_custom_target(spd_pico
        COMMAND ${CMAKE_COMMAND} -E echo
            "spd_pico is config-only: set PICO_SDK_PATH to a pico-sdk checkout."
        VERBATIM)
    set(SPD_PICO_STATUS "config-only (PICO_SDK_PATH unset)")
    return()
endif()

# ---- Branch B: SDK present -> real firmware -------------------------------
set(SPD_PICO_BOARD "pico2" CACHE STRING "Pico SDK board (pico2 = RP2350)")
set(SPD_PICO_PLATFORM "rp2350" CACHE STRING "Pico SDK platform")
set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "" FORCE)
set(PICO_PLATFORM "${SPD_PICO_PLATFORM}" CACHE STRING "" FORCE)

pico_sdk_init()

add_executable(spd_pico "${CMAKE_CURRENT_SOURCE_DIR}/src/main_pico.cpp")

file(GLOB_RECURSE _pico_hal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/rp2350/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/rp2350/*.c")
if(_pico_hal)
    target_sources(spd_pico PRIVATE ${_pico_hal})
else()
    message(STATUS " spd_pico: src/hal/rp2350/ is empty - no HAL backend yet")
endif()

target_link_libraries(spd_pico PRIVATE spd::core pico_stdlib)
spd_common_target(spd_pico)

# Embedded hardening: no exceptions, no RTTI, no heap surprises.
#
# IMPORTANT: these go on spd_core PUBLIC, not just on the executable. The engine
# lives in spd_core, so putting -fno-exceptions only on spd_pico would leave
# every engine translation unit still using exceptions on the target - the exact
# thing this port must not do. PUBLIC also propagates to anything linked in.
target_compile_options(spd_core PUBLIC
    -fno-exceptions -fno-rtti
    -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fno-threadsafe-statics)      # no __cxa_guard_acquire at runtime
target_compile_definitions(spd_core PUBLIC
    SPD_NO_EXCEPTIONS=1
    SPD_TARGET_PICO=1)

# Size-first optimisation. spd_options.cmake sets Release to -O2 for the PC
# (plenty of RAM); on the RP2350 flash is 4 MB and RAM 520 KB, so everything the
# firmware links must be -Os. GCC/Clang take the last -O on the line.
target_compile_options(spd_core PRIVATE
    $<$<CONFIG:Release>:-Os>
    $<$<CONFIG:Debug>:-Og>)
target_compile_options(spd_pico PRIVATE
    -ffunction-sections -fdata-sections
    $<$<CONFIG:Release>:-Os>
    -fno-fast-math -ffp-contract=off)
target_link_options(spd_pico PRIVATE
    -Wl,--gc-sections
    -Wl,--print-memory-usage)

# The SDK owns the final link (linker script, boot2, uf2 generation).
pico_add_extra_outputs(spd_pico)

set(SPD_PICO_STATUS "${SPD_PICO_BOARD} -> spd_pico.uf2")
message(STATUS " spd_pico: ${SPD_PICO_BOARD} (${SPD_PICO_PLATFORM})")
