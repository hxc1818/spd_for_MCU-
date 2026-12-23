// spd_pc entry point (SDL2 desktop build).
//
// This file is a thin bootstrap. It has to compile in three states, because
// the port is being built up by several workers in parallel:
//   1. src/hal/hal.h does not exist yet          -> explanatory message
//   2. hal.h exists but no game entry point yet  -> HAL smoke run
//   3. spd_game_main(argc, argv) is linked       -> hand over
//
// The real game loop lives in src/game/. Do not put game logic in this file.

#include <cstdio>
#include <cstdlib>
#include <cstring>

// SDL2's headers rename main() to SDL_main() on Windows: SDL2main provides the
// real entry point (WinMain) and calls SDL_main. Include SDL.h only when
// SDL2main is actually linked; otherwise keep main() untouched, even if an SDL
// header is pulled in transitively (e.g. by hal.h). Without this, linking
// SDL2main fails with "undefined symbol: SDL_main".
#if defined(SPD_PC_USE_SDL2MAIN)
#include <SDL.h>
#else
#define SDL_MAIN_HANDLED 1
#endif

#if __has_include("hal/hal.h")
#include "hal/hal.h"
#define SPD_HAVE_HAL_H 1
#endif

#include "debug/Replay.h"

// PC-only capture hook for the replay driver (Wave 78 lane A owns it):
// hal_pc_capture_argb() reads the SDL2 framebuffer back as ARGB pixels.
#if __has_include("hal/pc_sdl2/hal_pc_internal.h")
#include "hal/pc_sdl2/hal_pc_internal.h"
#define SPD_HAVE_PC_HAL_INTERNAL 1
#endif

// The game layer publishes spd_game_main from src/game/. The reference is
// deliberately NOT weak: a linker only pulls GameMain.cpp.obj out of
// libspd_core.a when an undefined symbol asks for it. SPD_PC_NO_GAME_MAIN is
// set from CMake only while src/game/ has no sources, so the bootstrap still
// links on every compiler (Clang, MinGW, MSVC) without weak-symbol tricks.
#ifdef SPD_PC_NO_GAME_MAIN
extern "C" int spd_game_main(int, char**) { return -1; }
#else
extern "C" int spd_game_main(int argc, char** argv);
#endif

namespace {

// Target panel geometry. Local constants so this file does not depend on how
// hal.h spells its size macros.
constexpr int kScreenW = 480;
constexpr int kScreenH = 320;

int run_hal_smoke_test() {
#ifdef SPD_HAVE_HAL_H
    std::printf("[spd_pc] hal.h present - running HAL smoke test\n");
    if (hal_display_init(kScreenW, kScreenH) != HAL_OK) {
        std::fprintf(stderr, "[spd_pc] hal_display_init failed\n");
        return 3;
    }
    HalDisplayCaps caps{};
    hal_display_caps(&caps);
    std::printf("[spd_pc] backend=%s display=%dx%d band=%d fps=%d t=%llums\n",
                hal_backend_name(), caps.width, caps.height,
                caps.band_height, caps.target_fps,
                static_cast<unsigned long long>(hal_time_ms()));
    hal_display_shutdown();
    return 0;
#else
    std::printf(
        "[spd_pc] skeleton build OK, but the port is not wired up yet:\n"
        "         src/hal/hal.h  : missing (owned by the HAL worker)\n"
        "         src/game/      : missing (owned by the game workers)\n"
        "         This binary exists so the build, link and ctest pipeline\n"
        "         can be verified end to end.\n");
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

#ifndef SPD_PC_NO_GAME_MAIN
    // ---- replay driver flags (Wave 78 lane B) --------------------------
    // The script timeline is advanced by GameMain::runHeadlessFrames; this
    // platform shell only parses the flags, installs the SDL2 capture hook and
    // loads the script. --frames (parsed by spd_game_main) still caps the run
    // and --selftest above still wins over a replay.
    const char* replayPath = nullptr;
    const char* shotsDir = nullptr;
    int shotEvery = 0;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--replay") == 0 && i + 1 < argc) {
            replayPath = argv[++i];
        } else if (std::strcmp(argv[i], "--shots") == 0 && i + 1 < argc) {
            shotsDir = argv[++i];
        } else if (std::strcmp(argv[i], "--shot-every") == 0 && i + 1 < argc) {
            shotEvery = std::atoi(argv[++i]);
        }
    }
    if (replayPath != nullptr) {
#ifdef SPD_HAVE_HAL_H
        // Script and shot paths follow the HAL file namespace (a relative path
        // lives under the writable root); resolve that root before reading.
        // Pass an absolute path for a script anywhere else on disk.
        (void)hal_files_init();
#endif
#ifdef SPD_HAVE_PC_HAL_INTERNAL
        spd::debug::Replay::setCapture(&hal_pc_capture_argb);
#endif
        spd::debug::Replay::setShotEvery(shotEvery);
        if (!spd::debug::Replay::load(replayPath,
                                     shotsDir != nullptr ? shotsDir
                                                         : "replay_shots")) {
            std::fprintf(stderr, "[spd_pc] could not load replay: %s\n",
                         replayPath);
            return 2;
        }
    }

    // --frames N and the normal game loop are handled by spd_game_main itself;
    // hand it the untouched argv so both keep working.
    return spd_game_main(argc, argv);
#else
    std::printf("[spd_pc] no game entry point linked yet (spd_game_main).\n");
    return run_hal_smoke_test();
#endif
}
