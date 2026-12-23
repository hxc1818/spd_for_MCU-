# spd_core - the platform-independent engine + game code.
#
# Everything that is neither HAL nor an entry point lives here. Sources are
# globbed with CONFIGURE_DEPENDS so that workers can drop files in without
# touching the build. Layout contract (see docs/LAYOUT.md):
#
#   src/compat/   Java-semantics shims (String, ArrayList, Math, Random, JSON)
#   src/noosa/    the ported noosa game framework (Game, Screen, Input...)
#   src/game/     the ported Shattered Pixel Dungeon content + logic
#   src/debug/    debug tooling (the scriptable replay driver)
#
# NOT here: src/hal/* implementations (platform specific) and src/main_*.cpp
# (entry points). Those belong to spd_pc / spd_pico.

include_guard(GLOBAL)

# ------------------------------------------------------ source discovery ----
# Default: glob. Convenient while the port is being built up by many workers -
# a new file needs no build edit.
#
# At M1 scale the reference tree is 1324 .java files / 235k lines, so spd_core
# will reach ~1200 translation units. `CONFIGURE_DEPENDS` makes the build tool
# re-check every globbed directory on EVERY invocation, which turns incremental
# builds into thousands of stat() calls. CI configures once per run so it is
# unaffected, but a developer's edit-build loop is not.
#
# So there is an escape hatch that does not change behaviour:
#   -DSPD_EXPLICIT_SOURCES=ON
# reads cmake/spd_sources.cmake (a generated list) instead of globbing.
# Generate that list with `python tools/gen_source_list.py`.
#
# Threshold guidance and measurements: docs/SCALING.md.
option(SPD_EXPLICIT_SOURCES
       "Use an explicit source list instead of globbing (large trees)"
       OFF)

set(SPD_CORE_SOURCES "")

if(SPD_EXPLICIT_SOURCES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/spd_sources.cmake")
        include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/spd_sources.cmake")
        message(STATUS " spd_core: explicit source list "
                       "(${CMAKE_CURRENT_SOURCE_DIR}/cmake/spd_sources.cmake)")
    else()
        message(WARNING
            "SPD_EXPLICIT_SOURCES=ON but cmake/spd_sources.cmake does not "
            "exist. Run `python tools/gen_source_list.py` first, or unset the "
            "option. Falling back to globbing.")
        set(SPD_EXPLICIT_SOURCES OFF)
    endif()
endif()

if(NOT SPD_EXPLICIT_SOURCES)
    file(GLOB_RECURSE SPD_CORE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/noosa/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/noosa/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/debug/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/debug/*.c")
endif()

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

# ------------------------------------------------------------- miniz ----
# Vendored deflate/gzip (third_party/miniz) so the save layer never depends on
# a system zlib. Built as its own target with warnings off - it is third-party
# C, not our code, and -Wextra would drown the real build output.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz/miniz.c")
    add_library(spd_miniz STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz/miniz.c")
    set_target_properties(spd_miniz PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON)
    target_include_directories(spd_miniz PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz")
    if(MSVC)
        target_compile_options(spd_miniz PRIVATE /w)
    else()
        target_compile_options(spd_miniz PRIVATE -w)
    endif()
    target_link_libraries(spd_core PUBLIC spd_miniz)
    target_compile_definitions(spd_core PUBLIC SPD_HAVE_MINIZ=1)
    message(STATUS " spd_core: vendored miniz linked (gzip/deflate)")
endif()

# -------------------------------------------------------- stb_vorbis ----
# Vendored OGG Vorbis decoder (third_party/stb_vorbis) for the PC audio path,
# following the miniz convention above: code includes it by basename
# (#include "stb_vorbis.c") through this target's PUBLIC include directory.
# INTERFACE, not STATIC: the implementation is compiled by the pc_sdl2 backend
# (src/hal/pc_sdl2/stb_vorbis_impl.cpp) and by the OGG test, never by this core
# library, so the RP2350 firmware does not carry the decoder's ~172 KB of
# setup state.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb_vorbis/stb_vorbis.c")
    add_library(spd_stb_vorbis INTERFACE)
    target_include_directories(spd_stb_vorbis INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb_vorbis")
    target_link_libraries(spd_core PUBLIC spd_stb_vorbis)
    message(STATUS " spd_core: vendored stb_vorbis include dir (OGG decode)")
endif()

# ------------------------------------------------------------- dr_mp3 ----
# Vendored MP3 decoder (third_party/dr_mp3) for the PC audio path, same
# convention as stb_vorbis above: code includes it by basename
# (#include "dr_mp3.h") through this target's PUBLIC include directory.
# INTERFACE, not STATIC: the implementation is compiled by the pc_sdl2 backend
# (src/hal/pc_sdl2/mp3_impl.cpp) and by the MP3 test, never by this core
# library, so the RP2350 firmware does not carry dr_mp3's decoder state.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/dr_mp3/dr_mp3.h")
    add_library(spd_dr_mp3 INTERFACE)
    target_include_directories(spd_dr_mp3 INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/dr_mp3")
    target_link_libraries(spd_core PUBLIC spd_dr_mp3)
    message(STATUS " spd_core: vendored dr_mp3 include dir (MP3 decode)")
endif()

# -------------------------------------------------------------- zlib ----
# Optional: if the host has zlib we expose it too, so the save layer can pick.
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(spd_core PUBLIC ZLIB::ZLIB)
    target_compile_definitions(spd_core PUBLIC SPD_HAVE_ZLIB=1)
    message(STATUS " spd_core: system zlib ${ZLIB_VERSION_STRING}")
endif()

# ------------------------------------------------------- stub anchor ----
# src/game may legitimately be empty while the port is bootstrapping. A static
# library with no translation units is an error on some generators, so we add
# one always-present TU of our own. It defines nothing a worker can collide with.
if(NOT SPD_CORE_SOURCES)
    message(STATUS " spd_core: no sources yet - using build anchor only")
    target_sources(spd_core PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/anchor.cpp")
else()
    list(LENGTH SPD_CORE_SOURCES _n)
    message(STATUS " spd_core: ${_n} source file(s)")
    unset(_n)
endif()
