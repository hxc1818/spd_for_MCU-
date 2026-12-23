/* Internal to the pc_sdl2 backend only — never included by the game.
 *
 * The SDL2 backend is split into two translation units so that a compile error
 * in the ~250-line filesystem layer never obscures one in the display/input
 * layer, and each unit stays small enough to reason about without a compiler:
 *
 *   sdl_hal.cpp        display, input, audio, time, lifecycle
 *   hal_files_pc.cpp   the path-based file API (5. group in hal.h)
 *
 * They share exactly this: the writable root, the write-accounting counter
 * and the debug frame readback.
 */
#ifndef SPD_HAL_PC_SDL2_INTERNAL_H
#define SPD_HAL_PC_SDL2_INTERNAL_H

#include <cstdint>
#include <stddef.h>

/* Resolved writable root, e.g. %APPDATA%\spd_mcu or $XDG_DATA_HOME/spd_mcu.
 * NUL-terminated, always set after hal_files_init(). Filled by hal_files_pc.cpp
 * and read by the lifecycle helpers in sdl_hal.cpp for logging. */
const char* hal_pc_files_root(void);

/* Total bytes successfully written through the HAL file API. Diagnostics only;
 * the stub backend reports the same figure through hal_stub_bytes_written(). */
extern long hal_pc_bytes_written;

/* Reads the last rendered frame as 0xAARRGGBB rows, top-down.
 * Returns HAL_OK, or HAL_ERR_IO when there is no renderer/target. */
int hal_pc_capture_argb(std::uint32_t* out, int width, int height);

#endif /* SPD_HAL_PC_SDL2_INTERNAL_H */
