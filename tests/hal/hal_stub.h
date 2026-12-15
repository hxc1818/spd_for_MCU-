/* Headless stub HAL — test hooks.
 * This header is NOT part of the game's contract; it exists so tests/harness
 * code can inspect and drive the stub backend (tests/hal/hal_stub.cpp).
 * The game must only ever include src/hal/hal.h.
 */
#ifndef SPD_HAL_STUB_H
#define SPD_HAL_STUB_H

#include "hal/hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- memory display ---------------------------------------------------- */

/* Whole framebuffer the stub renders into (w*h RGB565, row-major). */
uint16_t* hal_stub_fb(void);
/* Number of commit_band calls so far, and the last band actually written. */
int  hal_stub_commit_count(void);
int  hal_stub_last_band(int* y0, int* y1);
/* Reset framebuffer to 0 and clear counters; keeps caps/geometry. */
void hal_stub_reset_display(void);

/* ---- input ------------------------------------------------------------- */

/* Clear any queued synthetic input and the latched edge state. */
void hal_stub_reset_input(void);
/* Pretend a key bound to `action` is physically held for the next polls. */
void hal_stub_set_held(int action, int held);
/* One-frame edge without held state (tap). */
void hal_stub_tap(int action);
/* Set pointer state directly (framebuffer px). */
void hal_stub_set_pointer(int x, int y, int down);
/* Accumulate a wheel delta for the next poll (positive y = wheel up). */
void hal_stub_scroll(float x, float y);
/* Pretend the user closed the window. */
void hal_stub_request_quit(void);

/* ---- files ------------------------------------------------------------- */

/* Point the stub filesystem at a fresh empty temp dir; returns its path
 * (valid until the next call). Removes the previous dir's contents. */
const char* hal_stub_files_reset(const char* name);
/* Number of bytes written through the stub API (write accounting). */
long hal_stub_bytes_written(void);

/* ---- audio ------------------------------------------------------------- */

int  hal_stub_sample_count(void);         /* play_sample calls that succeeded */
int  hal_stub_pump_calls(void);
int  hal_stub_last_pump_frames(void);
const char* hal_stub_music_path(void);    /* "" when no stream is open */

/* ---- time -------------------------------------------------------------- */

/* Advance the stub clock (ms). hal_time_ms() returns base + advanced. */
void hal_stub_advance_ms(uint64_t delta);
void hal_stub_reset_time(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SPD_HAL_STUB_H */
