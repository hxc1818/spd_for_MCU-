# spd_tests - automatic ctest registration.
#
# Convention (no build-file edits needed to add a test):
#     tests/<suite>/test_<anything>.cpp   -> one executable, ctest name = <suite>
#     tests/<suite>/<helper>.cpp          -> compiled into that suite, no test
#
# All tests are EXCLUDE_FROM_ALL and gathered into the `spd_tests` target, so a
# plain `cmake --build .` only builds the game, and a suite that is still a stub
# cannot break the game build. CI builds --target spd_tests explicitly.

include_guard(GLOBAL)

set(SPD_TEST_COUNT 0)

if(NOT SPD_TESTS)
    return()
endif()

enable_testing()

# Headless HAL stub, shared by every test that needs to link a HAL without a
# window. Files named test_* are excluded so their main() never lands in here.
file(GLOB_RECURSE _hal_stub_src CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/hal/*.cpp")
list(FILTER _hal_stub_src EXCLUDE REGEX "/test_[^/]*\\.cpp$")

if(_hal_stub_src)
    add_library(spd_hal_stub STATIC ${_hal_stub_src})
    spd_common_target(spd_hal_stub)
    target_include_directories(spd_hal_stub PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/hal")
    set(SPD_HAL_STUB_LIB spd_hal_stub)
else()
    set(SPD_HAL_STUB_LIB "")
    message(STATUS " tests: no headless HAL stub yet (tests/hal/*.cpp)")
endif()

# The REAL RP2350 backend, compiled for the host. Without pico-sdk it takes the
# documented no-SDK fallbacks (pico_hal.h), which is exactly the PC-safe path.
# A test links either this or the stub, never both: both implement all hal.h
# symbols. Tests named test_pico_host_*.cpp opt in (see the loop below).
file(GLOB_RECURSE _pico_host_src CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/rp2350/*.cpp")
if(_pico_host_src)
    add_library(spd_hal_pico_host STATIC ${_pico_host_src})
    spd_common_target(spd_hal_pico_host)
    target_include_directories(spd_hal_pico_host PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src")
    set(SPD_HAL_PICO_HOST_LIB spd_hal_pico_host)
else()
    set(SPD_HAL_PICO_HOST_LIB "")
    message(STATUS " tests: no rp2350 backend yet (src/hal/rp2350/*.cpp)")
endif()

# EXCLUDE_FROM_ALL on the aggregate target itself: a custom target is otherwise
# always "out of date" and would drag every test into a plain `cmake --build .`.
# CI asks for it by name (--target spd_tests).
# A custom target with NO COMMAND is emitted by CMake as an empty build rule,
# and with `EXCLUDE_FROM_ALL` as a positional argument some generator versions
# emit the literal word as the command:
#   [9/10] cd .../build/ci-linux && EXCLUDE_FROM_ALL
#   /bin/sh: 1: EXCLUDE_FROM_ALL: not found
#   ninja: build stopped
# Setting the property afterwards is unambiguous and generates no command at all.
add_custom_target(spd_tests)
set_target_properties(spd_tests PROPERTIES EXCLUDE_FROM_ALL ON)

file(GLOB_RECURSE _test_src CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*/test_*.cpp")

foreach(_src IN LISTS _test_src)
    get_filename_component(_dir "${_src}" DIRECTORY)
    get_filename_component(_suite "${_dir}" NAME)
    get_filename_component(_stem "${_src}" NAME_WE)

    # Test name: the suite directory, unless a suite has several test files.
    set(_name "${_suite}")
    file(GLOB _siblings "${_dir}/test_*.cpp")
    list(LENGTH _siblings _sib_n)
    if(_sib_n GREATER 1)
        string(REGEX REPLACE "^test_" "" _short "${_stem}")
        set(_name "${_suite}.${_short}")
    endif()

    set(_tgt "spd_test_${_suite}_${_stem}")
    string(REGEX REPLACE "[^A-Za-z0-9_]" "_" _tgt "${_tgt}")

    add_executable(${_tgt} "${_src}")
    target_link_libraries(${_tgt} PRIVATE spd::core)
    if(_stem MATCHES "^test_pico_host_" AND SPD_HAL_PICO_HOST_LIB)
        # Opt-in: exercise the real backend instead of the stub.
        target_link_libraries(${_tgt} PRIVATE ${SPD_HAL_PICO_HOST_LIB})
    elseif(SPD_HAL_STUB_LIB)
        target_link_libraries(${_tgt} PRIVATE ${SPD_HAL_STUB_LIB})
    endif()
    spd_common_target(${_tgt})
    set_target_properties(${_tgt} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/tests")
    add_dependencies(spd_tests ${_tgt})
    set_target_properties(${_tgt} PROPERTIES EXCLUDE_FROM_ALL ON)

    # Golden-file tests read data relative to the repo root, not the build dir.
    # The path goes into a C string literal, so it must use forward slashes:
    # a Windows source dir like E:\proj\spd would otherwise become the invalid
    # escape sequence '\p' inside the literal.
    file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" _src_dir_cmake)
    target_compile_definitions(${_tgt} PRIVATE
        SPD_SOURCE_DIR="${_src_dir_cmake}")

    add_test(NAME "${_name}" COMMAND ${_tgt})
    set_tests_properties("${_name}" PROPERTIES
        TIMEOUT 300
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

    math(EXPR SPD_TEST_COUNT "${SPD_TEST_COUNT} + 1")
    message(STATUS " test ${_name} <- ${_src}")
endforeach()

if(SPD_TEST_COUNT EQUAL 0)
    message(STATUS " tests: none found yet (tests/*/test_*.cpp)")
endif()

# SPD_TEST_COUNT already in this scope
