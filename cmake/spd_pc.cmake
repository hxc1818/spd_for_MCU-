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

# src/main_pc.cpp calls spd_game_main() directly so the linker pulls
# GameMain.cpp.obj out of libspd_core.a. While src/game/ is empty that symbol
# does not exist on any compiler, so SPD_PC_NO_GAME_MAIN selects the bootstrap
# stub instead. Drop it the moment src/game/ provides real sources.
file(GLOB_RECURSE _pc_game_src CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp")
if(NOT _pc_game_src)
    target_compile_definitions(spd_pc PRIVATE SPD_PC_NO_GAME_MAIN=1)
    message(STATUS " spd_pc: src/game/ empty - using the bootstrap game main")
endif()

if(_pc_hal_kind STREQUAL "sdl2")
    target_sources(spd_pc PRIVATE ${_pc_hal})
    # sdl_hal.cpp completes the SDL2 backend (display/input/audio/time beside
    # the filesystem in hal_files_pc.cpp). A complete backend owns every hal.h
    # symbol, so linking the headless stub on top would only create duplicate
    # definitions and force --allow-multiple-definition for no reason.
    #
    # When sdl_hal.cpp is absent the backend is still partial, so the stub is
    # kept as a fallback to resolve the unimplemented entry points.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/pc_sdl2/sdl_hal.cpp")
        message(STATUS
            " spd_pc: complete pc_sdl2 HAL - not linking the headless stub")
    elseif(TARGET spd_hal_stub)
        target_link_libraries(spd_pc PRIVATE spd_hal_stub)
        if(NOT MSVC)
            target_link_options(spd_pc PRIVATE "-Wl,--allow-multiple-definition")
        endif()
        message(STATUS
            " spd_pc: SDL2 backend is partial - linking headless stub as fallback "
            "for the unimplemented HAL entry points")
    endif()
    if(TARGET SDL2::SDL2)
        # ORDER IS LOAD-BEARING on Windows with GNU ld: SDL2main is a STATIC
        # archive (libSDL2main.a) whose objects reference SDL2 symbols, while
        # SDL2 is a DLL import library (libSDL2.dll.a). ld resolves archives
        # left to right and never revisits one, so SDL2main MUST be linked
        # first. Linked after SDL2 it reports undefined references to
        # SDL_strlen, SDL_memcpy, SDL_free, SDL_wcslen and SDL_iconv_string
        # from SDL_windows_main.c.obj - exactly how the first real
        # windows-mingw CI run failed at the final link.
        #
        # src/main_pc.cpp includes SDL.h (which renames main() to SDL_main() on
        # Windows) only when SDL2main is linked, because SDL2main is what
        # provides the real entry point and calls SDL_main.
        if(TARGET SDL2::SDL2main AND NOT SPD_NO_SDL2MAIN)
            target_link_libraries(spd_pc PRIVATE SDL2::SDL2main)
            target_compile_definitions(spd_pc PRIVATE SPD_PC_USE_SDL2MAIN=1)
        endif()
        target_link_libraries(spd_pc PRIVATE SDL2::SDL2)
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
