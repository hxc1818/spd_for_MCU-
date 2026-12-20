/* rp2350 HAL backend - internal contract (not part of hal.h).
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The backend lives in src/hal/rp2350/ and is compiled only by the spd_pico
 * target (cmake/spd_pico.cmake globs this directory). It implements every
 * entry point of src/hal/hal.h, split by HAL group:
 *
 *   pico_hal.cpp      display, input, lifecycle, backend identity
 *   pico_audio.cpp    audio (voices, music stream, pull pump)
 *   pico_i2s.cpp      I2S output sink (PIO + DMA) fed by the audio pump
 *   pico_storage.cpp  files (RAM-backed until an SD/FatFS driver lands)
 *   pico_clock.cpp    time and the RP2350 hardware RNG
 *
 * PARITY: SPD_HAL_FUNCTION_LIST below is the single checklist of the hal.h
 * surface. ParityTable gives every entry the exact type of the corresponding
 * hal.h declaration via its X-macro signature, and kParityTable takes the
 * address of every one - so a backend that forgets an entry, or declares one
 * with the wrong signature, fails to compile on the Pico build, and the
 * headless test can assert the entry count without linking the backend.
 *
 * PC-SAFE: this header and every backend TU are guarded with
 * __has_include for pico-sdk headers, so the desktop configure never needs the
 * SDK. Without it the backend still compiles (against fallbacks) - it is just
 * not linked on PC, where pc_sdl2 or the headless stub is the HAL.
 *
 * STORAGE SEAM: the RP2350 has no filesystem of its own. This backend serves the
 * HAL Files group from a bounded RAM filesystem with the same path semantics;
 * an SD-card/FatFS driver plugs in behind it later. Saves therefore do NOT
 * survive a reboot yet - documented, not silent (hal_files_root() reports the
 * RAM root and the backend prints one warning at init).
 *
 * ALLOCATION CONTRACT (PICO-13): "no dynamic allocation" in docs/LAYOUT.md
 * means the HOT PATHS allocate nothing - it does not mean the backend never
 * touches the heap. Every call that runs per frame or per sample
 * (hal_audio_pump and the mixer, i2s_write_mono, hal_display_commit_band,
 * hal_input_poll, hal_time_ms) is allocation-free and uses static buffers
 * only. Allocation is allowed at init/shutdown and on file I/O, and every
 * site is bounded and enumerated here:
 *
 *   site                       bytes                    lifetime
 *   pico_hal.cpp               w*h*2 = 300 KiB at the   hal_display_init ..
 *     framebuffer              native 480x320            hal_display_shutdown
 *   pico_storage.cpp           geometric growth,        file slot ..
 *     file data                starts at 256 B, doubles  remove/shutdown
 *   pico_storage.cpp           16 B on the 32-bit        hal_files_open ..
 *     HalFile handle           target, per open handle   hal_files_close
 *
 * There is no new/delete in this backend. The framebuffer dominates the SRAM
 * budget: 480*320*2 = 307200 B of the RP2350's 520 KiB (532480 B, so 57.7%)
 * is gone before the game heap, the stack or any static buffer. That is why
 * it is a heap allocation with an explicit HAL_ERR_NOMEM path instead of a
 * 300 KiB static array - it costs nothing while the display is shut down, and
 * it is the first thing that should move to the board's 8 MB PSRAM
 * (SPD_BOARD_PSRAM_SIZE_BYTES) once a PSRAM allocator is wired in. The
 * backend's static data already totals about 52 KiB (40.5 KiB audio + I2S
 * buffers: 32 KiB sample arena, 4 KiB I2S ring, 2 KiB mixer accumulator,
 * 2.5 KiB WAV/cache scratch; plus ~11.5 KiB RAM FS tables), so a second fixed
 * 300 KiB arena would not fit beside the game. Hence: documented exception,
 * not static arenas.
 */
#ifndef SPD_HAL_RP2350_PICO_HAL_H
#define SPD_HAL_RP2350_PICO_HAL_H

#include <cstdint>

#include "hal/hal.h"

/* The complete hal.h surface, one line per extern "C" entry point.
 * X(return type, name, (parameter list)) */
#define SPD_HAL_FUNCTION_LIST(X)                                               \
	X(int,         hal_display_init,          (int w, int h))                  \
	X(void,        hal_display_shutdown,       (void))                          \
	X(void,        hal_display_caps,           (HalDisplayCaps* out))           \
	X(int,         hal_display_commit_band,    (int y0, int y1,                 \
	                                           const uint16_t* rgb565))        \
	X(int,         hal_display_commit_frame,   (const uint16_t* rgb565))        \
	X(int,         hal_display_present,        (void))                          \
	X(void,        hal_display_invalidate,     (int y0, int y1))                \
	X(int,         hal_input_poll,             (HalInputState* out))            \
	X(int,         hal_input_push_action,      (int action))                    \
	X(int,         hal_input_push_pointer,     (int x, int y, int down,         \
	                                           int pressed, int released))     \
	X(int,         hal_input_push_scroll,      (float x, float y))              \
	X(const char*, hal_action_name,            (int action))                    \
	X(int,         hal_files_init,             (void))                          \
	X(void,        hal_files_shutdown,         (void))                          \
	X(int,         hal_files_exists,           (const char* path))              \
	X(int32_t,     hal_files_size,             (const char* path))              \
	X(int32_t,     hal_files_read,             (const char* path, void* buf,    \
	                                           int32_t cap))                  \
	X(int32_t,     hal_files_write,            (const char* path,              \
	                                           const void* buf, int32_t len))  \
	X(HalFile*,    hal_files_open,             (const char* path,              \
	                                           const char* mode))             \
	X(int32_t,     hal_files_read_at,          (HalFile* f, void* buf,         \
	                                           int32_t len))                  \
	X(int32_t,     hal_files_write_at,         (HalFile* f, const void* buf,    \
	                                           int32_t len))                  \
	X(int64_t,     hal_files_seek,             (HalFile* f, int64_t offset,     \
	                                           int whence))                   \
	X(int64_t,     hal_files_tell,             (HalFile* f))                    \
	X(int,         hal_files_flush,            (HalFile* f))                    \
	X(int,         hal_files_close,            (HalFile* f))                    \
	X(int,         hal_files_mkdir,            (const char* path))              \
	X(int,         hal_files_mkdirs,           (const char* path))              \
	X(int,         hal_files_remove,           (const char* path))              \
	X(int,         hal_files_rmdir,            (const char* path))              \
	X(int,         hal_files_rename,           (const char* from,              \
	                                           const char* to))               \
	X(int,         hal_files_list,             (const char* dir,               \
	                                           HalDirVisitor visit,           \
	                                           void* user))                   \
	X(const char*, hal_files_root,             (void))                          \
	X(int32_t,     hal_audio_play_sample,      (int32_t id, float vol,          \
	                                           float pitch))                  \
	X(int,         hal_audio_load_sample,      (int32_t id, const char* path))  \
	X(int,         hal_audio_pause_samples,    (int paused))                    \
	X(int,         hal_audio_samples_paused,   (void))                          \
	X(int,         hal_audio_unload_sample,    (int32_t id))                    \
	X(int,         hal_audio_music_stream_open, (const char* path))             \
	X(int,         hal_audio_music_stop,       (void))                          \
	X(int,         hal_audio_music_set_looping, (int looping))                  \
	X(int,         hal_audio_music_completed,  (void))                          \
	X(int,         hal_audio_music_set_volume, (float vol))                     \
	X(float,       hal_audio_music_volume,     (void))                          \
	X(int,         hal_audio_pump,             (int16_t* out, int frames))      \
	X(void,        hal_audio_set_enabled,      (int enabled))                   \
	X(int,         hal_audio_enabled,         (void))                           \
	X(void,        hal_audio_set_volume,       (float vol))                     \
	X(float,       hal_audio_volume,           (void))                          \
	X(void,        hal_audio_shutdown,         (void))                          \
	X(uint64_t,    hal_time_ms,                (void))                          \
	X(int,         hal_init_all,               (int w, int h))                  \
	X(void,        hal_shutdown_all,           (void))                          \
	X(const char*, hal_backend_name,           (void))

namespace spd {
namespace pico {

/* Same member names as the hal.h entry points, each typed by that entry
 * point's own signature (through the X-macro list above). */
struct ParityTable {
#define SPD_PICO_HAL_FIELD(ret, name, args) ret (*name) args;
	SPD_HAL_FUNCTION_LIST(SPD_PICO_HAL_FIELD)
#undef SPD_PICO_HAL_FIELD
};

/* Every hal.h entry point, addressed. Defined as inline constexpr so both the
 * Pico build and the headless parity test can see it; the test only inspects
 * the type, never odr-uses the table. */
inline constexpr ParityTable kParityTable = {
#define SPD_PICO_HAL_INIT(ret, name, args) &name,
	SPD_HAL_FUNCTION_LIST(SPD_PICO_HAL_INIT)
#undef SPD_PICO_HAL_INIT
};

/* Number of entries in SPD_HAL_FUNCTION_LIST: the pinned hal.h surface size
 * (53 at the time of writing). If hal.h grows, the list is incomplete and
 * this number changes only when the list is updated deliberately. */
inline constexpr int kParityEntryCount = 0
#define SPD_PICO_HAL_COUNT(ret, name, args) + 1
    SPD_HAL_FUNCTION_LIST(SPD_PICO_HAL_COUNT)
#undef SPD_PICO_HAL_COUNT
    ;

/* ------------------------------------------------------------- extras --- */
/* Backend extensions that hal.h does not cover (no HAL group exists yet). */

/* RP2350 hardware RNG (get_rand_32 on the SDK, a seeded PRNG otherwise).
 * Never blocks and never returns the same value twice in a row by accident. */
uint32_t random_u32(void);

/* Monotonic microseconds, the finer-grained sibling of hal_time_ms(). */
uint64_t time_us(void);

/* Bind a GPIO pin to a semantic action (board bring-up hook for buttons).
 * The next hal_input_poll() reports press/release edges for it like a key.
 * Returns HAL_OK, HAL_ERR_INVAL or HAL_ERR_NOSPACE. */
int input_bind_gpio(int gpio, int action);

/* Mount point of the persistent filesystem, or null while storage is the
 * RAM-backed fallback. The SD/FatFS driver will return its mount path here. */
const char* persistent_root(void);

/* Print the board pin map (one line per peripheral, sentinel as "--") to
 * stderr. Called by hal_init_all(); also useful from a bring-up shell. */
void board_report(void);

}  // namespace pico
}  // namespace spd

#endif /* SPD_HAL_RP2350_PICO_HAL_H */
