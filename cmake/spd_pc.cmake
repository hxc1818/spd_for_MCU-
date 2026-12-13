# spd_pc - the SDL2 desktop target.
#
# SDL2 is expected to be provided by the user or by CI; we never vendor it and
# never fetch it. If it is missing we still configure cleanly: spd_pc is then
# built from a stub entry point that explains what to install. Set
# -DSPD_PC_REQUIRE_SDL2=ON (CI does) to turn a missing SDL2 into a hard error.

include_guard(GLOBAL)

set(SPD_PC_STATUS "disabled" PARENT_SCOPE)
set(SPD_PC_REQUIRE_SDL2 OFF CACHE BOOL
    "Fail configuration when SDL2 cannot be found (CI sets this)")

if(NOT SPD_PC)
    set(SPD_PC_STATUS "disabled (-DSPD_PC=OFF)")
    return()
endif()

find_package(SDL2 QUIET)

if(SDL2_FOUND)
    add_executable(spd_pc
        "${CMAKE_CURRENT_SOURCE_DIR}/src/main_pc.cpp")

    file(GLOB_RECURSE _pc_hal CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/pc_sdl2/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/pc_sdl2/*.c")
    if(_pc_hal)
        target_sources(spd_pc PRIVATE ${_pc_hal})
    else()
        message(STATUS " spd_pc: src/hal/pc_sdl2/ is empty - HAL stub only")
        target_sources(spd_pc PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/hal_stub.cpp")
    endif()

    target_link_libraries(spd_pc PRIVATE spd::core)
    spd_common_target(spd_pc)

    # SDL2 provides SDL2::SDL2 (2.0.12+), SDL2::SDL2main and SDL2::SDL2-static.
    # Prefer the imported targets; fall back to the classic variables so that
    # older/foreign SDL2 configs still work.
    if(TARGET SDL2::SDL2)
        target_link_libraries(spd_pc PRIVATE SDL2::SDL2)
        if(TARGET SDL2::SDL2main AND NOT SPD_NO_SDL2MAIN)
            target_link_libraries(spd_pc PRIVATE SDL2::SDL2main)
        endif()
    else()
        target_include_directories(spd_pc PRIVATE ${SDL2_INCLUDE_DIRS})
        target_link_libraries(spd_pc PRIVATE ${SDL2_LIBRARIES})
        target_link_directories(spd_pc PRIVATE ${SDL2_LIBRARY_DIRS})
    endif()

    if(WIN32 AND NOT SPD_NO_SDL2MAIN)
        target_link_options(spd_pc PRIVATE -municode)
        set_target_properties(spd_pc PROPERTIES WIN32_EXECUTABLE ON)
    endif()

    # Sanitizers: PC Debug only. The RP2350 build never gets them.
    if(SPD_SANITIZE AND NOT MSVC AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(spd_pc PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(spd_pc PRIVATE
            -fsanitize=address,undefined)
        message(STATUS " spd_pc: ASan+UBSan enabled (Debug)")
    endif()

    set(SPD_PC_STATUS "SDL2 ${SDL2_VERSION} -> ${CMAKE_BINARY_DIR}/bin/spd_pc")
    message(STATUS " spd_pc: SDL2 found (${SDL2_VERSION})")
elseif(SPD_PC_REQUIRE_SDL2)
    message(FATAL_ERROR
        "spd_pc requires SDL2 and SPD_PC_REQUIRE_SDL2=ON, but find_package(SDL2) "
        "failed.\n  Debian/Ubuntu : sudo apt-get install libsdl2-dev\n"
        "  macOS         : brew install sdl2\n"
        "  Windows       : use -DSDL2_DIR=<path-to>/cmake or vcpkg's toolchain")
else()
    # Configure-clean fallback: a stub binary that tells the user what is
    # missing. Keeps `cmake --build` and `ctest` green on a machine without
    # SDL2 (which is the case for the author of this skeleton).
    message(STATUS " spd_pc: SDL2 NOT found - building stub entry point")
    add_executable(spd_pc
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/anchor/pc_stub_main.cpp")
    target_link_libraries(spd_pc PRIVATE spd::core)
    spd_common_target(spd_pc)
    target_compile_definitions(spd_pc PRIVATE SPD_PC_NO_SDL2=1)
    set(SPD_PC_STATUS "stub (SDL2 not found; install libsdl2-dev)")
endif()

set(SPD_PC_STATUS "${SPD_PC_STATUS}" PARENT_SCOPE)
