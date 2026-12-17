# stb_vorbis

Single-file OGG Vorbis decoder, vendored unmodified.

- **Version:** v1.22 (`stb_vorbis.c`)
- **Upstream:** https://github.com/nothings/stb (`stb_vorbis.c`), http://nothings.org/stb_vorbis/
- **Licence:** public domain / MIT (dual, see the licence block at the end of
  `stb_vorbis.c`). The file is redistributed verbatim.
- **Used by:** the `pc_sdl2` HAL audio path (`src/hal/pc_sdl2/audio_mix.h`), for
  streaming music decode and one-shot sample decode.

## How it is compiled

`stb_vorbis.c` is both the header and the implementation. It is included by
basename (`#include "stb_vorbis.c"`), resolved through the `spd_stb_vorbis`
target's PUBLIC include directory (`cmake/spd_core.cmake`, the same convention
as `miniz.h`/`spd_miniz`):

- `src/hal/pc_sdl2/audio_mix.h` includes it **header-only**
  (`STB_VORBIS_HEADER_ONLY`) so the inline stream helpers see the API.
- Exactly **one** translation unit per binary compiles the implementation:
  - `spd_pc`: `src/hal/pc_sdl2/stb_vorbis_impl.cpp` (picked up by the existing
    `src/hal/pc_sdl2/*.cpp` glob in `cmake/spd_pc.cmake` - no source-list edit
    needed);
  - `tests/hal/test_wave41_ogg.cpp`: includes the implementation itself, because
    that test links `spd_core` + `spd_hal_stub`, not the SDL2 backend.

Never include the full implementation from two TUs of the same binary.

## RP2350

Not built into the RP2350 firmware. Decoding one of the shipped 44.1 kHz stereo
music tracks needs ~172 KB of setup state alone (`setup_memory_required` =
176296 bytes, plus 4 KB temp and the output buffers) out of 520 KB of SRAM, so
the Pico HAL keeps the documented offline WAV conversion path instead - see
`src/hal/rp2350/pico_audio.cpp`.
