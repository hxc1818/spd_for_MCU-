// spd_pc entry point (SDL2 desktop build).
//
// This file is a thin bootstrap. It is written to compile in three states,
// because the port is being built up by several workers in parallel:
//   1. src/hal/hal.h does not exist yet          -> stub message + exit 0
//   2. hal.h exists but no game entry point yet  -> HAL smoke run
//   3. spd::game::main_entry(argc, argv) exists  -> hand over
//
// The real game loop lives in src/game/, not here. Do not put game logic in
// this file.

#include <cstdio>
#include <cstring>

#if __has_include("hal/hal.h")
#include "hal/hal.h"
#define SPD_HAVE_HAL_H 1
#endif

// The game layer publishes this symbol when it is ready. Weak declaration so
// the linker does not fail while the game layer is still empty.
#if defined(__GNUC__) || defined(__clang__)
extern "C" int spd_game_main(int argc, char** argv) __attribute__((weak));
#define SPD_WEAK_GAME_MAIN 1
#elif defined(_MSC_VER)
extern "C" int spd_game_main(int argc, char** argv);
// MSVC has no portable weak symbols; the game layer must supply it or the
// stub below is used. Set SPD_PC_NO_GAME_MAIN to force the stub.
#ifndef SPD_PC_NO_GAME_MAIN
#define SPD_PC_NO_GAME_MAIN 1
#endif
#endif

#ifdef SPD_PC_NO_GAME_MAIN
extern "C" int spd_game_main(int, char**) { return -1; }
#endif

namespace {

// Target panel geometry. Kept local so this file does not depend on names
// that hal.h (owned by the HAL worker) may spell differently.
constexpr int kScreenW = 480;
constexpr int kScreenH = 320;

int run_hal_smoke_test() {
#ifdef SPD_HAVE_HAL_H
    std::printf("[spd_pc] hal.h present - running display smoke test\n");
    if (hal_display_init(kScreenW, kScreenH) != 0) {
        std::fprintf(stderr, "[spd_pc] hal_display_init failed\n");
        return 3;
    }
    std::printf("[spd_pc] display %dx%d OK, t=%dms\n",
                kScreenW, kScreenH, hal_time_ms());
    return 0;
#else
    std::printf(
        "[spd_pc] skeleton build OK, but the port is not wired up yet:\n"
        "         src/hal/hal.h      : missing (owned by the HAL worker)\n"
        "         src/game/          : missing (owned by the game workers)\n"
        "         This binary exists so that the build, link and ctest\n"
        "         pipeline can be verified end to end.\n");
    return 0;
#endif
}

}  // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("spd_pc 4.0.3 (skeleton)\n");
            return 0;
        }
        if (std::strcmp(argv[i], "--selftest") == 0) {
            return run_hal_smoke_test();
        }
    }

    if (spd_game_main != nullptr) {
        return spd_game_main(argc, argv);
    }

    std::printf("[spd_pc] no game entry point linked yet (spd_game_main).\n");
    return run_hal_smoke_test();
}
