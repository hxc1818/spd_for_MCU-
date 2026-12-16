/* rp2350 HAL backend - internal contract (not part of hal.h).
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The backend lives in src/hal/rp2350/ and is compiled only by the spd_pico
 * target (cmake/spd_pico.cmake globs this directory). It implements every
 * entry point of src/hal/hal.h, split by HAL group:
 *
 *   pico_hal.cpp      display, input, lifecycle, backend identity
 *   pico_audio.cpp    audio (voices, music stream, pull pump)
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
	X(int,         hal_audio_music_stream_open, (const char* path))             \
	X(int,         hal_audio_music_stop,       (void))                          \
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
 * (46 at the time of writing). If hal.h grows, the list is incomplete and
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

}  // namespace pico
}  // namespace spd

#endif /* SPD_HAL_RP2350_PICO_HAL_H */
