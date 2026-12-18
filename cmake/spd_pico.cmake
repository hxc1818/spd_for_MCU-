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
# The save layer only needs miniz's in-memory deflate/inflate and CRC32 APIs.
# Newlib's file-time/utime surface is not available on this target, and none of
# miniz's archive/file helpers are used by the firmware, so compile them out.
if(TARGET spd_miniz)
    target_compile_definitions(spd_miniz PRIVATE
        MINIZ_NO_STDIO=1 MINIZ_NO_TIME=1)
endif()

# PICO_PLATFORM was resolved and normalized in spd_pico_import.cmake, before
# the SDK preload read it. Do NOT push SPD_PICO_PLATFORM's default back into
# PICO_PLATFORM here: doing that after the preload had already chosen
# "rp2350-arm-s" reset it to the family name "rp2350", so src/CMakeLists.txt
# cached PICO_PLATFORM_CMAKE_FILE=${PICO_SDK_PATH}/src/rp2350.cmake, which does
# not exist, and every later configure reused that cached path.
set(SPD_PICO_BOARD "pico2" CACHE STRING "Pico SDK board (pico2 = RP2350)")
set(SPD_PICO_PLATFORM "rp2350-arm-s" CACHE STRING
    "Pico SDK platform, concrete (rp2350-arm-s / rp2350-riscv)")
# spd_pico_import.cmake already selected the custom board. Do not overwrite it
# with the stock fallback here, or the 16 MB board header silently disappears.
if(NOT PICO_BOARD)
    set(PICO_BOARD "${SPD_PICO_BOARD}" CACHE STRING "" FORCE)
endif()
if(NOT PICO_PLATFORM)
    set(PICO_PLATFORM "${SPD_PICO_PLATFORM}" CACHE STRING "" FORCE)
endif()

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

# hardware_pio + hardware_dma are NOT part of pico_stdlib: the I2S audio sink
# (src/hal/rp2350/pico_i2s.cpp) drives a PIO state machine from a DMA ring, so
# both libraries and the clock query (clock_get_hz) must be linked explicitly.
target_link_libraries(spd_pico PRIVATE spd::core pico_stdlib
    hardware_pio hardware_dma hardware_clocks)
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

# ---------------------------------------------------------------- report ----
# State the board and the flash size ACTUALLY resolved, in the configure log.
#
# boards/spd_rp2350.h has never been compiled against a real SDK, so its
# "16 MB flash" claim is unverified. Printing the number here means a wrong
# header shows up as `flash size bytes: 4194304` in the CI log instead of being
# discovered on hardware. Parsed from the resolved board header, not assumed.
set(SPD_PICO_FLASH_SIZE_BYTES "unknown")
set(_board_header "")
foreach(_dir IN LISTS PICO_BOARD_HEADER_DIRS)
    if(EXISTS "${_dir}/${PICO_BOARD}.h")
        set(_board_header "${_dir}/${PICO_BOARD}.h")
        break()
    endif()
endforeach()
if(NOT _board_header)
    # The SDK keeps its own boards in this well-known location.
    if(EXISTS "${SPD_PICO_SDK_PATH}/src/boards/include/boards/${PICO_BOARD}.h")
        set(_board_header
            "${SPD_PICO_SDK_PATH}/src/boards/include/boards/${PICO_BOARD}.h")
    endif()
endif()

if(_board_header)
    file(STRINGS "${_board_header}" _flash_lines
         REGEX "^[ \t]*#define[ \t]+PICO_FLASH_SIZE_BYTES")
    if(_flash_lines)
        list(GET _flash_lines 0 _flash_line)
        string(REGEX REPLACE
               "^[ \t]*#define[ \t]+PICO_FLASH_SIZE_BYTES[ \t]+" ""
               _flash_expr "${_flash_line}")
        # Evaluate simple arithmetic like (16 * 1024 * 1024); otherwise show
        # the expression verbatim rather than guessing a number.
        string(REGEX REPLACE "[() \t]" "" _flash_expr_clean "${_flash_expr}")
        if(_flash_expr_clean MATCHES "^[0-9*+]+$")
            math(EXPR SPD_PICO_FLASH_SIZE_BYTES "${_flash_expr_clean}" OUTPUT_FORMAT DECIMAL)
        else()
            set(SPD_PICO_FLASH_SIZE_BYTES "${_flash_expr}")
        endif()
    endif()
    message(STATUS " spd_pico: board header ${_board_header}")
else()
    message(STATUS " spd_pico: board header for '${PICO_BOARD}' NOT FOUND - "
                   "cannot verify the flash size")
endif()

message(STATUS " spd_pico: board=${PICO_BOARD} platform=${PICO_PLATFORM}")
message(STATUS " spd_pico: flash size bytes=${SPD_PICO_FLASH_SIZE_BYTES}")

if(SPD_PICO_FLASH_SIZE_BYTES MATCHES "^[0-9]+$")
    if(SPD_PICO_FLASH_SIZE_BYTES LESS 16000000)
        message(WARNING
            "spd_pico: resolved flash size is ${SPD_PICO_FLASH_SIZE_BYTES} "
            "bytes, but this BOM has 16 MB (16777216). The custom board header "
            "may not have been picked up; stock pico2 is 4 MB. Set "
            "-DSPD_PICO_CUSTOM_BOARD=OFF to accept 4 MB deliberately.")
    endif()
endif()

set(SPD_PICO_STATUS
    "${PICO_BOARD}, flash ${SPD_PICO_FLASH_SIZE_BYTES} B -> spd_pico.uf2")
message(STATUS " spd_pico: ${SPD_PICO_STATUS}")
