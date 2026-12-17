/* pc_sdl2 backend - compiles the vendored OGG Vorbis decoder into spd_pc.
 *
 * stb_vorbis is a single-file library (third_party/stb_vorbis/stb_vorbis.c):
 * audio_mix.h includes it header-only for the declarations, and exactly one
 * translation unit per binary compiles the implementation. This is spd_pc's.
 * The file is reached as #include "stb_vorbis.c" through the spd_stb_vorbis
 * include directory (cmake/spd_core.cmake), never a parent-relative path; the
 * pc_sdl2 source glob (cmake/spd_pc.cmake) picks up this C++ file in the HAL
 * directory, so no source-list edit is needed.
 * tests/hal/test_wave41_ogg.cpp includes the
 * implementation itself because that test links spd_core + spd_hal_stub, not
 * this backend.
 *
 * The vendored file is third-party C and is not modified: its one warning
 * (a tautological pointer compare) is silenced here instead.
 */
#if defined(__GNUC__)  // clang defines it too and understands these pragmas
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtautological-compare"
#endif
#include "stb_vorbis.c"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
