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

// 256 mono frames is ~11.6 ms at HAL_AUDIO_RATE: one small pull per tick keeps
// the I2S DMA ring fed without a timer of its own in this placeholder loop.
constexpr int kAudioFrames = 256;
#ifdef SPD_HAVE_HAL_H
constexpr uint32_t kAudioPeriodMs =
    (uint32_t)kAudioFrames * 1000u / (uint32_t)HAL_AUDIO_RATE;
#endif
}  // namespace

int main() {
#ifdef SPD_HAVE_PICO_SDK
    stdio_init_all();
#endif
    std::printf("\n[spd_pico] Shattered Pixel Dungeon 4.0.3 - RP2350 boot\n");

#ifdef SPD_HAVE_HAL_H
    if (hal_init_all(kScreenW, kScreenH) != 0) {
        std::printf("[spd_pico] FATAL: HAL init failed\n");
        for (;;) {
#ifdef SPD_HAVE_PICO_SDK
            tight_loop_contents();
#endif
        }
    }
    std::printf("[spd_pico] HAL %s ready: %dx%d at t=%dms\n",
                hal_backend_name(), kScreenW, kScreenH, (int)hal_time_ms());

    // Placeholder service loop: keep the pull-model mixer and the I2S sink
    // running until the real game loop replaces it.
    int16_t audio[kAudioFrames];
    uint64_t nextAudio = hal_time_ms();
    for (;;) {
        const uint64_t now = hal_time_ms();
        if (now >= nextAudio) {
            hal_audio_pump(audio, kAudioFrames);
            nextAudio = now + kAudioPeriodMs;
        }
#ifdef SPD_HAVE_PICO_SDK
        tight_loop_contents();
#endif
    }
#else
    std::printf("[spd_pico] hal.h not present yet - skeleton firmware only\n");
    for (;;) {
#ifdef SPD_HAVE_PICO_SDK
        tight_loop_contents();
#endif
    }
#endif
}
