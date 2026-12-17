# dr_mp3

Single-file MP3 decoder, vendored unmodified.

- **Version:** v0.7.3 (`dr_mp3.h`, 2026-01-17)
- **Upstream:** https://github.com/mackron/dr_libs
- **Licence:** public domain / MIT-0 (dual, see the licence block at the end of
  `dr_mp3.h`). The file is redistributed verbatim.
- **Used by:** the `pc_sdl2` HAL audio path (`src/hal/pc_sdl2/audio_mix.h`), for
  streaming music decode and one-shot sample decode.

## How it is compiled

`dr_mp3.h` is both the header and the implementation. It is included by
basename (`#include "dr_mp3.h"`), resolved through the `spd_dr_mp3` target's
PUBLIC include directory (`cmake/spd_core.cmake`, the same convention as
`miniz.h`/`spd_miniz` and `stb_vorbis.c`/`spd_stb_vorbis`):

- `src/hal/pc_sdl2/audio_mix.h` includes it for the **declarations** only, so
  the inline MP3 sample decode is available to any TU that wants it.
- Exactly **one** translation unit per binary compiles the implementation:
  - `spd_pc`: `src/hal/pc_sdl2/mp3_impl.cpp` (picked up by the existing
    `src/hal/pc_sdl2/*.cpp` glob in `cmake/spd_pc.cmake` - no source-list edit
    needed);
  - `tests/hal/test_wave42_mp3.cpp`: includes the implementation itself,
    because that test links `spd_core` + `spd_hal_stub`, not the SDL2 backend.

Never include the full implementation from two TUs of the same binary.

## RP2350

Not built into the RP2350 firmware. Measured with this version on the host
toolchain, `sizeof(drmp3)` is **32,376 bytes** (the decoder scratch inside it is
16,256 bytes), plus the stream's 512-frame caches. That is far smaller than
stb_vorbis's ~172 KB setup state, but the Pico HAL still has no I2S/PWM output
wired, so MP3 stays PC-only for now and the documented WAV conversion path is
unchanged - see `src/hal/rp2350/pico_audio.cpp`.
