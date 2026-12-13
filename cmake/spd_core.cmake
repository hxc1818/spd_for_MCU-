# spd_core - the platform-independent engine + game code.
#
# Everything that is neither HAL nor an entry point lives here. Sources are
# globbed with CONFIGURE_DEPENDS so that workers can drop files in without
# touching the build. Layout contract (see docs/LAYOUT.md):
#
#   src/compat/   Java-semantics shims (String, ArrayList, Math, Random, JSON)
#   src/noosa/    the ported noosa game framework (Game, Screen, Input...)
#   src/game/     the ported Shattered Pixel Dungeon content + logic
#
# NOT here: src/hal/* implementations (platform specific) and src/main_*.cpp
# (entry points). Those belong to spd_pc / spd_pico.

include_guard(GLOBAL)

file(GLOB_RECURSE SPD_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/noosa/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/noosa/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.c")

add_library(spd_core STATIC ${SPD_CORE_SOURCES})
add_library(spd::core ALIAS spd_core)
spd_common_target(spd_core)

target_include_directories(spd_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

# -------------------------------------------------- exceptions / RTTI ----
# The RP2350 build must not depend on exceptions or RTTI (they cost flash and
# unwind tables). SPD_NO_EXCEPTIONS lets the PC build be compiled the same way,
# which is how CI proves the game code never relies on either.
if(SPD_NO_EXCEPTIONS)
    if(MSVC)
        target_compile_options(spd_core PUBLIC /EHs-c- /GR-)
    else()
        target_compile_options(spd_core PUBLIC -fno-exceptions -fno-rtti)
    endif()
    target_compile_definitions(spd_core PUBLIC SPD_NO_EXCEPTIONS=1)
    message(STATUS " spd_core: exceptions and RTTI DISABLED")
else()
    message(STATUS " spd_core: exceptions and RTTI enabled (host default)")
endif()

# ------------------------------------------------------- stub anchor ----
# src/game may legitimately be empty while the port is bootstrapping. A static
# library with no translation units is an error on some generators, so we add
# one always-present TU of our own (src/_spd_anchor.cpp). It defines nothing
# that another worker can collide with.
if(NOT SPD_CORE_SOURCES)
    message(STATUS " spd_core: no sources yet - using build anchor only")
    target_sources(spd_core PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/anchor.cpp")
endif()

if(SPD_CORE_SOURCES)
    list(LENGTH SPD_CORE_SOURCES _n)
    message(STATUS " spd_core: ${_n} source file(s)")
    unset(_n)
endif()
