# Shared options, language level and the float-determinism guard.
#
# HARD RULE: -ffast-math is never allowed anywhere in this project.
# Gameplay simulation uses floating point; contraction/fast-math changes
# results and breaks cross-platform determinism. spd_options.cmake hard-fails
# the configure step if any of those flags show up in the user's CXX flags.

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

# --------------------------------------------------------- float guard ----
# Inspect every place a user could smuggle a non-deterministic flag in.
set(_spd_bad_regex "-ffast-math|-Ofast|-ffinite-math-only|-funsafe-math-optimizations|-fassociative-math|-freciprocal-math|-fno-signed-zeros|-fno-trapping-math|/fp:fast")
set(_spd_user_flags
    "${CMAKE_CXX_FLAGS}"
    "${CMAKE_CXX_FLAGS_DEBUG}"
    "${CMAKE_CXX_FLAGS_RELEASE}"
    "${CMAKE_C_FLAGS}")
foreach(_f IN LISTS _spd_user_flags)
    if(_f MATCHES "${_spd_bad_regex}")
        message(FATAL_ERROR
            "Float-determinism violation: non-deterministic flag found in "
            "CMAKE_*_FLAGS:\n    ${_f}\n"
            "-ffast-math / -Ofast / /fp:fast are forbidden in this project "
            "(the simulation must produce identical results on x86-64, "
            "ARM Cortex-M33 and every host in between). Remove the flag.")
    endif()
endforeach()
unset(_spd_user_flags)
unset(_f)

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

# ------------------------------------------------- per-config opt levels ----
# Debug  : no optimisation, asserts on, debug info.
# Release: PC is -O2 (speed, plenty of RAM); the RP2350 target overrides to
#          -Os in spd_pico.cmake because flash is 4 MB and RAM is 520 KB.
# Never -O3-with-fast-math: -O3 alone is fine, -Ofast is not (see the guard).
if(NOT MSVC)
    set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING "" FORCE)
    set(CMAKE_C_FLAGS_DEBUG     "-O0 -g" CACHE STRING "" FORCE)
    set(CMAKE_C_FLAGS_RELEASE   "-O2 -DNDEBUG" CACHE STRING "" FORCE)
endif()

# -------------------------------------------------------------- helper ----
# spd_common_target(<target>) : language-level + warning settings shared by
# every target we build ourselves. Deliberately does NOT touch exceptions or
# RTTI - those are decided per target (embedded disables them, PC keeps them).
function(spd_common_target target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    set(_warn "")
    if(MSVC)
        list(APPEND _warn /W4)
        if(SPD_WERROR)
            list(APPEND _warn /WX)
        endif()
    else()
        list(APPEND _warn -Wall -Wextra -Wno-unused-parameter)
        if(SPD_WERROR)
            list(APPEND _warn -Werror)
        endif()
    endif()
    target_compile_options(${target} PRIVATE ${_warn})

    # Re-assert the guard at compile time, per target, so that a toolchain
    # file cannot sneak a non-deterministic flag past the configure check.
    if(NOT MSVC)
        target_compile_options(${target} PRIVATE
            -fno-fast-math            # explicitly ask for IEEE semantics
            -ffp-contract=off         # no FMA contraction: differs per CPU
            $<$<CONFIG:Release>:-fno-math-errno>)
    else()
        target_compile_options(${target} PRIVATE /fp:precise)
    endif()
endfunction()
