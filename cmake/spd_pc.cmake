# spd_pc - the SDL2 desktop target.
#
# SDL2 is provided by the user or by CI; we never vendor it and never fetch it.
# If it is missing we still configure cleanly: spd_pc becomes a stub binary that
# prints install instructions. -DSPD_PC_REQUIRE_SDL2=ON (CI) makes a missing
# SDL2 a hard configure error instead.
#
# This file is included AFTER spd_tests.cmake, so the headless HAL stub target
# (spd_hal_stub) already exists when we choose a backend.

include_guard(GLOBAL)

set(SPD_PC_REQUIRE_SDL2 OFF CACHE BOOL
    "Fail configuration when SDL2 cannot be found (CI sets this)")

if(NOT SPD_PC)
    set(SPD_PC_STATUS "disabled (-DSPD_PC=OFF)")
    return()
endif()

# --------------------------------------------------------- backend ----
set(_pc_hal "")
file(GLOB_RECURSE _pc_hal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/pc_sdl2/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/pc_sdl2/*.c")

set(_pc_hal_kind "sdl2")
if(NOT _pc_hal)
    if(TARGET spd_hal_stub)
        set(_pc_hal_kind "headless-stub")
    else()
        set(_pc_hal_kind "noop-anchor")
    endif()
endif()

# ------------------------------------------------------------ SDL2 ----
find_package(SDL2 QUIET)
set(_pc_sdl2_ok ${SDL2_FOUND})
# The headless stub needs no SDL2 at all.
if(_pc_hal_kind STREQUAL "headless-stub")
    set(_pc_sdl2_ok TRUE)
endif()

if(NOT _pc_sdl2_ok)
    if(SPD_PC_REQUIRE_SDL2)
        message(FATAL_ERROR
            "spd_pc requires SDL2 and SPD_PC_REQUIRE_SDL2=ON, but "
            "find_package(SDL2) failed.\n"
            "  Debian/Ubuntu : sudo apt-get install libsdl2-dev\n"
            "  macOS         : brew install sdl2\n"
            "  Windows       : -DSDL2_DIR=<path>/lib/cmake/SDL2")
    endif()
    message(STATUS " spd_pc: SDL2 NOT found - building stub entry point")
    add_executable(spd_pc
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/pc_stub_main.cpp")
    target_link_libraries(spd_pc PRIVATE spd::core)
    spd_common_target(spd_pc)
    set(SPD_PC_STATUS "stub (SDL2 not found; install libsdl2-dev)")
    return()
endif()

# ------------------------------------------------------- executable ----
add_executable(spd_pc "${CMAKE_CURRENT_SOURCE_DIR}/src/main_pc.cpp")
target_link_libraries(spd_pc PRIVATE spd::core)
spd_common_target(spd_pc)

# src/main_pc.cpp calls spd_game_main() through a weak symbol on GCC/Clang.
# MSVC has no portable weak symbols, so there we supply a stub until the game
# layer exists. The moment src/game/ provides real sources, drop the stub.
file(GLOB_RECURSE _pc_game_src CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp")
if(MSVC AND NOT _pc_game_src)
    target_compile_definitions(spd_pc PRIVATE SPD_PC_NO_GAME_MAIN=1)
    message(STATUS " spd_pc: src/game/ empty - MSVC gets a stubbed game main")
endif()

if(_pc_hal_kind STREQUAL "sdl2")
    target_sources(spd_pc PRIVATE ${_pc_hal})
    # The SDL2 backend is currently PARTIAL: src/hal/pc_sdl2/ implements the
    # filesystem (hal_files_*) but not display/input/audio/time. Linking only
    # those sources left hal_display_init, hal_backend_name, hal_time_ms and
    # friends undefined, which surfaced as a link failure - not a compile error,
    # so it looked like a missing library rather than an incomplete backend.
    #
    # Until the backend is complete, link the headless stub as a FALLBACK so
    # every symbol resolves. The real SDL2 implementations must win where they
    # exist, so the stub's duplicates are tolerated and the first definition
    # (from _pc_hal, listed first) is the one kept.
    #
    # This is deliberately ugly and deliberately temporary: the correct end
    # state is a complete pc_sdl2 backend with no stub linked at all. Tracked as
    # a TODO in docs/LAYOUT.md.
    if(TARGET spd_hal_stub)
        target_link_libraries(spd_pc PRIVATE spd_hal_stub)
        if(NOT MSVC)
            target_link_options(spd_pc PRIVATE "-Wl,--allow-multiple-definition")
        endif()
        message(STATUS
            " spd_pc: SDL2 backend is partial - linking headless stub as fallback "
            "for the unimplemented HAL entry points")
    endif()
    if(TARGET SDL2::SDL2)
        target_link_libraries(spd_pc PRIVATE SDL2::SDL2)
        # src/main_pc.cpp includes SDL.h (which renames main() to SDL_main() on
        # Windows) only when SDL2main is linked, because SDL2main is what
        # provides the real entry point and calls SDL_main.
        if(TARGET SDL2::SDL2main AND NOT SPD_NO_SDL2MAIN)
            target_link_libraries(spd_pc PRIVATE SDL2::SDL2main)
            target_compile_definitions(spd_pc PRIVATE SPD_PC_USE_SDL2MAIN=1)
        endif()
    else()
        target_link_libraries(spd_pc PRIVATE ${SDL2_LIBRARIES})
        target_include_directories(spd_pc PRIVATE ${SDL2_INCLUDE_DIRS})
    endif()
    if(WIN32)
        # WIN32_EXECUTABLE selects the WinMain entry point. SDL2main provides
        # it; without SDL2main (SPD_NO_SDL2MAIN=ON) MSVC would look for WinMain
        # and fail to link, so keep the console entry point in that case.
        if(TARGET SDL2::SDL2main AND NOT SPD_NO_SDL2MAIN)
            set_target_properties(spd_pc PROPERTIES WIN32_EXECUTABLE ON)
        endif()
    endif()
elseif(_pc_hal_kind STREQUAL "headless-stub")
    target_link_libraries(spd_pc PRIVATE spd_hal_stub)
    message(STATUS " spd_pc: no SDL2 backend yet - linking headless HAL stub")
else()
    target_sources(spd_pc PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/hal_stub.cpp")
    message(STATUS " spd_pc: no HAL backend at all - linking no-op anchor")
endif()

# Sanitizers: PC Debug only, and never on MSVC. Uses a generator expression
# rather than CMAKE_BUILD_TYPE because multi-config generators (Visual Studio,
# Xcode) leave CMAKE_BUILD_TYPE empty at configure time.
if(SPD_SANITIZE AND NOT MSVC)
    target_compile_options(spd_pc PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
    target_link_options(spd_pc PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    message(STATUS " spd_pc: ASan+UBSan enabled for Debug configuration")
endif()

set(SPD_PC_STATUS "SDL2 ${SDL2_VERSION} / ${_pc_hal_kind}")
message(STATUS " spd_pc: SDL2 ${SDL2_VERSION}, HAL backend: ${_pc_hal_kind}")
