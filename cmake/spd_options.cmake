# Shared options, language level and the float-determinism guard.
#
# This file is included BEFORE project(), so it must only define options and
# functions - it must not inspect compiler flags (they are not resolved yet).
# The guard and the per-config flags are invoked by cmake/spd_config.cmake
# after project(). See the comment at the top of that file for why.
#
# HARD RULE: -ffast-math is never allowed anywhere in this project.
# Gameplay simulation uses floating point; fast-math changes results and breaks
# cross-platform determinism.

include_guard(GLOBAL)

# ---------------------------------------------------------------- options ----
option(SPD_PC          "Build the SDL2 desktop target spd_pc"          ON)
option(SPD_PICO        "Build the RP2350 target spd_pico"              ON)
option(SPD_TESTS       "Build the test binaries and enable ctest"      ON)
option(SPD_SANITIZE    "Enable ASan+UBSan on PC Debug builds"          ON)
option(SPD_WERROR      "Treat warnings as errors (PC only)"            OFF)
option(SPD_NO_EXCEPTIONS
       "Compile spd_core with -fno-exceptions -fno-rtti (RP2350 parity)" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

# ------------------------------------------------------- language level ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)      # -std=c++17, not gnu++17
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --------------------------------------------- float determinism guard ----
# A function, so it can be called after project() when the flags are real.
function(spd_assert_float_determinism)
    set(_bad "-ffast-math|-Ofast|-ffinite-math-only|-funsafe-math-optimizations|-fassociative-math|-freciprocal-math|-fno-signed-zeros|/fp:fast")
    set(_all_flags
        "${CMAKE_CXX_FLAGS}"
        "${CMAKE_CXX_FLAGS_DEBUG}"
        "${CMAKE_CXX_FLAGS_RELEASE}"
        "${CMAKE_C_FLAGS}"
        "${CMAKE_C_FLAGS_DEBUG}"
        "${CMAKE_C_FLAGS_RELEASE}"
        "${CMAKE_EXE_LINKER_FLAGS}")
    foreach(_f IN LISTS _all_flags)
        if(_f MATCHES "${_bad}")
            message(FATAL_ERROR
                "Float-determinism violation: non-deterministic flag found in "
                "the build flags:\n    ${_f}\n"
                "-ffast-math / -Ofast / -ffinite-math-only / /fp:fast are "
                "forbidden in this project. The simulation must produce "
                "identical results on x86-64, ARM Cortex-M33 and every host in "
                "between. Remove the flag (check any toolchain file too).")
        endif()
    endforeach()
endfunction()

# ------------------------------------------------- per-config opt levels ----
function(spd_set_config_flags)
    # Debug  : no optimisation, asserts on, debug info.
    # Release: PC is -O2 (speed, plenty of RAM). The RP2350 target overrides to
    #          -Os in spd_pico.cmake, because flash is 4 MB and RAM is 520 KB.
    # Never -Ofast: -O3 alone would be legal, -Ofast is not (see the guard).
    if(NOT MSVC)
        set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g"       CACHE STRING "" FORCE)
        set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING "" FORCE)
        set(CMAKE_C_FLAGS_DEBUG     "-O0 -g"       CACHE STRING "" FORCE)
        set(CMAKE_C_FLAGS_RELEASE   "-O2 -DNDEBUG" CACHE STRING "" FORCE)
        set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG" CACHE STRING "" FORCE)
        set(CMAKE_CXX_FLAGS_MINSIZEREL     "-Os -DNDEBUG"    CACHE STRING "" FORCE)
    endif()
endfunction()

# -------------------------------------------------------------- helper ----
# spd_common_target(<target>) : language level + warnings shared by every
# target we build ourselves. Deliberately does NOT touch exceptions or RTTI -
# those are decided per target (embedded disables them, PC keeps them).
function(spd_common_target target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(SPD_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        target_compile_options(${target} PRIVATE /fp:precise)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
        if(SPD_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
        # Re-assert IEEE semantics per target, so the property survives someone
        # compiling a single object out of the build tree.
        target_compile_options(${target} PRIVATE
            -fno-fast-math       # explicitly ask for IEEE semantics
            -ffp-contract=off)   # no FMA contraction: differs per CPU
    endif()
endfunction()
