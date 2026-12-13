// spd_pico entry point (RP2350).
//
// This file is compiled by arm-none-eabi-gcc against pico-sdk. It is NOT
// compiled on the dev machine (no SDK, no cross compiler) - CI is the first
// place it is ever built. Keep it minimal and free of exceptions/RTTI.

#include <cstdio>

#if __has_include("pico/stdlib.h")
#include "pico/stdlib.h"
#define SPD_HAVE_PICO_SDK 1
#endif

#if __has_include("hal/hal.h")
#include "hal/hal.h"
#define SPD_HAVE_HAL_H 1
#endif

namespace {
constexpr int kScreenW = 480;
constexpr int kScreenH = 320;
}  // namespace

int main() {
#ifdef SPD_HAVE_PICO_SDK
    stdio_init_all();
#endif
    std::printf("\n[spd_pico] Shattered Pixel Dungeon 4.0.3 - RP2350 boot\n");

#ifdef SPD_HAVE_HAL_H
    if (hal_display_init(kScreenW, kScreenH) != 0) {
        std::printf("[spd_pico] FATAL: display init failed\n");
        for (;;) {
#ifdef SPD_HAVE_PICO_SDK
            tight_loop_contents();
#endif
        }
    }
    std::printf("[spd_pico] display %dx%d ready at t=%dms\n",
                kScreenW, kScreenH, hal_time_ms());
#else
    std::printf("[spd_pico] hal.h not present yet - skeleton firmware only\n");
#endif

    // Placeholder idle loop. Replaced by the game loop once src/game/ lands.
    for (;;) {
#ifdef SPD_HAVE_PICO_SDK
        tight_loop_contents();
#endif
    }
}
