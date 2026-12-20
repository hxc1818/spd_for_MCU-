/* SPD-MCU HAL — platform abstraction boundary.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * This header is the ONLY contract between the game (src/noosa, src/game) and a
 * platform backend. It is C++17 but deliberately "C ABI-ish": plain structs, no
 * classes, no templates, no exceptions, no RTTI, no allocation in the hot paths.
 * Backends: src/hal/pc_sdl2/ (desktop) and src/hal/rp2350/ (RP2350 target).
 * A headless stub used by tests and by the build skeleton lives in tests/hal/.
 *
 * Groups, and nothing else:
 *   1. Display  — banded RGB565 commit (480x320 native)
 *   2. Input    — semantic actions + pointer
 *   3. Files    — path-based open/read/write/exists/mkdir/remove/list
 *   4. Audio    — sample trigger + music stream + mono pull pump
 *   5. Time     — monotonic milliseconds
 *
 * Conventions
 *  - Colours are RGB565, packed 0bRRRRRGGGGGGBBBBB (high byte = red/green,
 *    matching the byte order used by ILI9488/ST7796 panels and by
 *    SDL_PIXELFORMAT_RGB565 on little-endian hosts).
 *  - Coordinates are pixels, origin top-left, y down (Shattered's convention).
 *  - Every function is safe to call before init; uninitialised groups return a
 *    failure code instead of crashing.
 *  - No function here may block for longer than one frame budget, except file
 *    I/O and music_stream_open (both documented as blocking).
 *
 * Linkage: every function below has C linkage (extern "C") so the backend
 * translation units, the headless stub and any C-flavoured host can all link
 * the same symbols. Do NOT re-declare these functions yourself: include this
 * header and define them once in exactly one backend TU. A second, hand-written
 * set of declarations in a different linkage mode is a hard compile error
 * ("conflicting declaration ... with 'C' linkage") and has already broken CI.
 */
#ifndef SPD_HAL_H
#define SPD_HAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Native panel geometry. The game renders at exactly this size. */
#define HAL_DISPLAY_W 480
#define HAL_DISPLAY_H 320

/* Maximum number of simultaneous one-shot samples. */
#define HAL_AUDIO_MAX_VOICES 8

/* Size of the one-shot sample id space: ids passed to hal_audio_load_sample()
 * and hal_audio_play_sample() are 0..HAL_AUDIO_MAX_SAMPLES-1. The game keys
 * this by its sound-table index, so it must stay >= the number of sounds. */
#define HAL_AUDIO_MAX_SAMPLES 96

/* Mono sample rate of the pull model. */
#define HAL_AUDIO_RATE 22050

/* Return codes. Negative = error, 0 = ok. Do not renumber; backends share it. */
enum HalResult {
	HAL_OK            =  0,
	HAL_ERR_INVAL     = -1,  /* bad argument (null pointer, out-of-range, ...) */
	HAL_ERR_IO        = -2,  /* open/read/write/remove failed */
	HAL_ERR_NOENT     = -3,  /* path does not exist */
	HAL_ERR_EXISTS    = -4,  /* path already exists (mkdir) */
	HAL_ERR_NOSPACE   = -5,  /* filesystem or band buffer full */
	HAL_ERR_UNSUPPORTED = -6, /* backend has no implementation (e.g. rp2350 WIP) */
	HAL_ERR_NOMEM     = -7   /* allocation failed */
};

/* ======================================================================
 * 1. Display
 * ====================================================================== */

/* Pixel format of every band handed to hal_display_commit_band(). */
enum HalPixelFormat {
	HAL_PF_RGB565 = 0
};

typedef struct HalDisplayCaps {
	int  width;              /* native width, pixels */
	int  height;             /* native height, pixels */
	int  target_fps;         /* what the backend wants to be driven at (30/60) */
	int  band_height;        /* max rows per commit; >= height means one band */
	int  full_frame;         /* 1 if a whole-frame path exists (hal_display_commit_frame) */
	int  supports_vsync;     /* 1 if commit may block until the panel is ready */
	int  pixel_format;       /* enum HalPixelFormat */
	int  preferred_scale;    /* integer upscale the backend would like (1..4), 0 = n/a */
} HalDisplayCaps;

/* Initialise the panel/window. Returns HAL_OK or a negative HalResult.
 * Idempotent: a second call re-configures. w/h must be HAL_DISPLAY_W/H unless
 * the backend reports otherwise through hal_display_caps(). */
int  hal_display_init(int w, int h);
void hal_display_shutdown(void);

/* Query capabilities. Never fails; fills in whatever the backend knows. */
void hal_display_caps(HalDisplayCaps* out);

/* THE contract: present rows [y0, y1) of the framebuffer.
 * rgb565 points at (y1 - y0) * width pixels, tightly packed, top row first.
 * Backends may copy immediately or retain the pointer until the next commit;
 * callers must therefore treat the buffer as borrowed only for this call
 * (retaining is an optimisation, not something callers rely on).
 * Returns HAL_OK, or HAL_ERR_INVAL if the range is empty/out of bounds. */
int  hal_display_commit_band(int y0, int y1, const uint16_t* rgb565);

/* Optional whole-frame convenience path. Returns HAL_ERR_UNSUPPORTED when
 * caps.full_frame == 0; otherwise equivalent to one commit_band(0, height). */
int  hal_display_commit_frame(const uint16_t* rgb565);

/* Present whatever has been committed and pump the platform event queue
 * (SDL: SDL_PumpEvents / texture upload / RenderPresent). Call once per frame
 * after the last commit_band(). Returns HAL_OK, or HAL_ERR_UNSUPPORTED if the
 * backend presents inside commit_band (rp2350 DMA path). */
int  hal_display_present(void);

/* Cheap dirty-rect hint: mark rows [y0,y1) as needing redraw this frame.
 * Backends without double buffering may ignore it. */
void hal_display_invalidate(int y0, int y1);

/* ======================================================================
 * 2. Input
 * ====================================================================== */

/* Semantic actions, mirroring com.shatteredpixel.shatteredpixeldungeon.SPDAction.
 * HAL_ACT_NONE must be 0 so a zeroed HalInputState means "nothing pressed".
 * Names/order are frozen: the game's action table indexes into this enum. */
enum HalAction {
	HAL_ACT_NONE = 0,

	/* movement / turn */
	HAL_ACT_N,
	HAL_ACT_S,
	HAL_ACT_E,
	HAL_ACT_W,
	HAL_ACT_NW,
	HAL_ACT_NE,
	HAL_ACT_SW,
	HAL_ACT_SE,
	HAL_ACT_WAIT_OR_PICKUP,

	/* inventory & quickslots */
	HAL_ACT_INVENTORY,
	HAL_ACT_QUICKSLOT_1,
	HAL_ACT_QUICKSLOT_2,
	HAL_ACT_QUICKSLOT_3,
	HAL_ACT_QUICKSLOT_4,
	HAL_ACT_QUICKSLOT_5,
	HAL_ACT_QUICKSLOT_6,

	/* inspect / rest */
	HAL_ACT_EXAMINE,
	HAL_ACT_REST,

	/* UI navigation */
	HAL_ACT_BACK,
	HAL_ACT_CONFIRM,       /* Enter / touch tap on a focused widget */
	HAL_ACT_CONFIRM_ALT,   /* secondary confirm (GameAction "confirm_alt") */
	HAL_ACT_CYCLE,         /* Tab: cycle target */
	HAL_ACT_ZOOM_IN,
	HAL_ACT_ZOOM_OUT,
	HAL_ACT_HERO_INFO,
	HAL_ACT_JOURNAL,
	HAL_ACT_MENU,          /* menu / pause */

	/* auto-target tags */
	HAL_ACT_TAG_ATTACK,
	HAL_ACT_TAG_ACTION,
	HAL_ACT_TAG_LOOT,
	HAL_ACT_TAG_RESUME,

	HAL_ACT_COUNT
};

/* Pointer / touch state. Coordinates are framebuffer pixels (not window px),
 * so a 2x desktop window still reports 0..479 / 0..319. */
typedef struct HalPointer {
	int16_t x;             /* last known x, -1 when no pointer has been seen */
	int16_t y;             /* last known y, -1 when no pointer has been seen */
	uint8_t down;          /* currently held (mouse button / finger on screen) */
	uint8_t pressed;       /* went down since the previous poll (edge, 1 frame) */
	uint8_t released;      /* went up since the previous poll (edge, 1 frame) */
	uint8_t _pad;
} HalPointer;

/* Input snapshot for one frame. */
typedef struct HalInputState {
	/* Actions that went down since the previous poll, in press order.
	 * A key held across frames appears only on the frame it went down;
	 * use held[] for continuous movement. */
	int32_t     pressed_count;
	uint8_t     pressed[8];   /* enum HalAction */

	/* Actions currently held (bitmask over enum HalAction, 32 bits used). */
	uint32_t    held;

	HalPointer  pointer;

	/* D-pad / analogue stick as an 8-way direction, one of the 8 movement
	 * actions or HAL_ACT_NONE. Redundant with held[] but cheaper for the
	 * movement code path and required for touch-drag steering. */
	uint8_t     direction;
	uint8_t     _pad[3];

	/* Set to 1 by the backend when the user asked to quit (window close,
	 * Esc-long-press, power button). The game decides what to do. */
	uint8_t     quit_requested;
	uint8_t     _pad2[3];

	/* Wheel/trackpad scroll accumulated since the previous poll, in wheel
	 * clicks. Latched and reported exactly once, like the pressed edges:
	 * the next poll reports 0. Positive scroll_y is wheel away from the
	 * user ("up"), matching SDL's e.wheel.y; positive scroll_x is right. */
	float       scroll_x;
	float       scroll_y;
} HalInputState;

/* Fill *out with this frame's input and return the number of pressed actions
 * (== out->pressed_count), or a negative HalResult on error.
 * The backend latches edges: each press is reported exactly once. */
int hal_input_poll(HalInputState* out);

/* Inject synthetic input (tests, replay, headless harness). The queued action
 * is delivered by the next hal_input_poll as if it had been pressed. */
int hal_input_push_action(int action);
/* Same for pointer: (x,y) in framebuffer pixels; pressed/released are edges. */
int hal_input_push_pointer(int x, int y, int down, int pressed, int released);
/* Same for scroll: (x,y) in wheel clicks, accumulated until the next poll. */
int hal_input_push_scroll(float x, float y);

/* Human-readable name of an action ("n", "quickslot_1", ...). Never NULL. */
const char* hal_action_name(int action);

/* ======================================================================
 * 3. Files
 * ====================================================================== */

typedef struct HalDirEntry {
	char     name[64];     /* NUL-terminated basename */
	uint8_t  is_dir;
	uint8_t  _pad[3];
	uint32_t size;         /* bytes, 0 for directories */
} HalDirEntry;

/* Directory listing callback: return 0 to continue, nonzero to stop. */
typedef int (*HalDirVisitor)(void* user, const HalDirEntry* entry);

/* Initialise the filesystem (mount SD card / set base dir). Idempotent. */
int  hal_files_init(void);
void hal_files_shutdown(void);

/* All paths are relative to the backend's writable root unless they start with
 * '/' (POSIX) or match "X:" (Windows), which are treated as absolute.
 * Forward and back slashes are both accepted. */
int  hal_files_exists(const char* path);

/* Whole-file helpers. Read fills a caller buffer; returns bytes read or a
 * negative HalResult. When size is known, prefer hal_files_size + malloc. */
int32_t hal_files_size(const char* path);                  /* bytes, or <0 */
int32_t hal_files_read(const char* path, void* buf, int32_t cap);
int32_t hal_files_write(const char* path, const void* buf, int32_t len); /* truncates */

/* Chunked access for files too big to slurp (music, save levels). */
typedef struct HalFile HalFile; /* opaque; owned by the backend */
HalFile* hal_files_open(const char* path, const char* mode); /* "rb","wb","ab","r+b" */
int32_t  hal_files_read_at(HalFile* f, void* buf, int32_t len);
int32_t  hal_files_write_at(HalFile* f, const void* buf, int32_t len);
int64_t  hal_files_seek(HalFile* f, int64_t offset, int whence); /* 0=set,1=cur,2=end */
int64_t  hal_files_tell(HalFile* f);
int      hal_files_flush(HalFile* f);
int      hal_files_close(HalFile* f);   /* NULL is a no-op returning HAL_OK */

int  hal_files_mkdir(const char* path);  /* one level; HAL_ERR_EXISTS if present */
int  hal_files_mkdirs(const char* path); /* recursive */
int  hal_files_remove(const char* path); /* file only; see rmdir for dirs */
int  hal_files_rmdir(const char* path);  /* must be empty */
int  hal_files_rename(const char* from, const char* to);
int  hal_files_list(const char* dir, HalDirVisitor visit, void* user);

/* Base writable directory for saves/options, NUL-terminated, always set after
 * hal_files_init(). Empty string if the backend has none. */
const char* hal_files_root(void);

/* ======================================================================
 * 4. Audio
 * ====================================================================== */

/* Fire-and-forget one-shot sample. `id` is a backend-agnostic asset id chosen
 * by the game's sound table; `vol` and `pitch` are 0..1 and 0.5..2.0 (1.0 =
 * nominal). Returns a voice handle >= 0, or a negative HalResult when muted,
 * disabled or out of voices (callers must tolerate failure silently). */
int32_t hal_audio_play_sample(int32_t id, float vol, float pitch);

/* SAMPLE BANK: load a WAV file into the one-shot bank under `id`
 * (0..HAL_AUDIO_MAX_SAMPLES-1). The backend decodes it once - RIFF/WAVE PCM
 * 8/16/24/32-bit (float32 where the backend decodes it), mono/stereo, any rate
 * (voices resample to HAL_AUDIO_RATE) - and hal_audio_play_sample() then only
 * looks the id up. Loading an id again replaces it; an id lives until
 * hal_audio_unload_sample() or hal_audio_shutdown().
 * Returns HAL_OK, HAL_ERR_INVAL (bad id / null path), HAL_ERR_NOENT (missing
 * file), HAL_ERR_IO (short read), HAL_ERR_UNSUPPORTED (not a decodable WAV) or
 * HAL_ERR_NOMEM (the backend's bank is full - RP2350 has a bounded arena).
 * An id that was never loaded is SILENT: play_sample() returns a negative
 * HalResult, never a synthesized fallback tone and never a crash. */
int hal_audio_load_sample(int32_t id, const char* path);

/* SAMPLE VOICE CONTROL. Java's Sample.pause()/resume() act on every Sound
 * object; the HAL has one voice pool and no per-voice handles, so pausing
 * freezes every one-shot voice (music keeps playing). Voices started while
 * paused are frozen too - a documented simplification of libGDX's
 * per-instance pause. Returns HAL_OK; the getter returns the last value set
 * (0 until changed). */
int hal_audio_pause_samples(int paused);
int hal_audio_samples_paused(void);

/* Drop a loaded sample (Java's Sound.dispose()): voices playing it end on the
 * next mix. Returns HAL_OK, HAL_ERR_INVAL for an out-of-range id, or
 * HAL_ERR_NOENT when the id holds nothing. The RP2350's bounded PCM arena is
 * not reclaimed - see src/hal/rp2350/pico_audio.cpp. */
int hal_audio_unload_sample(int32_t id);

/* Start background music from a file. Opening is blocking (SD may take tens
 * of ms). Pass NULL to stop. Returns HAL_OK or a negative HalResult. Backends
 * decode RIFF/WAVE only; a `.ogg` name is retried as the matching `.wav`
 * staged by tools/convert_audio.py, so converted music plays. The stream loops
 * by default; see hal_audio_music_set_looping(). */
int hal_audio_music_stream_open(const char* path);
int hal_audio_music_stop(void);

/* MUSIC STREAM CONTROL. The HAL owns one music stream; these entries
 * configure it while it plays.
 *
 * Looping mirrors libGDX Music.setLooping(): 1 (the default) wraps at the end
 * of the track, 0 plays it once and then reports completion through
 * hal_audio_music_completed(). The setting is kept across open/stop, so a
 * playlist can configure it before opening the next track. Returns HAL_OK. */
int hal_audio_music_set_looping(int looping);

/* MUSIC COMPLETION, the OnCompletionListener signal: returns 1 exactly once
 * after a non-looping stream has reached its end, and 0 otherwise. Reading it
 * consumes the event, so the next call returns 0 until another stream ends.
 * A looping stream never completes (it wraps instead). */
int hal_audio_music_completed(void);

/* Per-source music gain, 0..1 (clamped), independent of the master
 * hal_audio_set_volume(): a fade envelope goes here so fading music does not
 * also duck the one-shot samples. set returns HAL_OK; the getter returns the
 * last value set (1.0 until changed). */
int   hal_audio_music_set_volume(float vol);
float hal_audio_music_volume(void);

/* PULL MODEL: the game's mixer calls this each frame to obtain mono audio.
 * Writes exactly `frames` int16 samples (zero-filled when disabled or starved)
 * and returns frames written, or a negative HalResult. Must never block. */
int hal_audio_pump(int16_t* out, int frames);

/* Master switch + volume (0..1, linear). Disabled = silent but still pumping. */
void hal_audio_set_enabled(int enabled);
int  hal_audio_enabled(void);
void hal_audio_set_volume(float vol);   /* clamped to 0..1 */
float hal_audio_volume(void);
void hal_audio_shutdown(void);

/* ======================================================================
 * 5. Time
 * ====================================================================== */

/* Monotonic milliseconds since an arbitrary epoch (boot / backend init).
 * Must not go backwards and must not wrap within 49 days. */
uint64_t hal_time_ms(void);

/* ======================================================================
 * Lifecycle convenience (not a new group: just ordering helpers)
 * ====================================================================== */

/* init time -> files -> display -> audio; logs and returns the first error. */
int  hal_init_all(int w, int h);
void hal_shutdown_all(void);

/* Backend identity, for logging: "pc_sdl2", "rp2350", "stub". */
const char* hal_backend_name(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SPD_HAL_H */
