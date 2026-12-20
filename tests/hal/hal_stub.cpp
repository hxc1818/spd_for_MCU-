/* Headless stub HAL — implements every function in hal.h without a window.
 * Used by tests and by any tool that needs to link the game on a machine with
 * no display. Backend name: "stub".
 *
 * Not part of the game's contract; test hooks live in tests/hal/hal_stub.h.
 * No exceptions, no RTTI, no SDL.
 */
#include "hal/hal.h"
#include "hal_stub.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#  include <direct.h>
#  include <windows.h>
#else
#  include <dirent.h>
#  include <sys/stat.h>
#  include <sys/types.h>
#  include <unistd.h>
#endif

namespace {

/* ---- display ---------------------------------------------------------- */

uint16_t g_fb[HAL_DISPLAY_W * HAL_DISPLAY_H];
int      g_disp_w = HAL_DISPLAY_W;
int      g_disp_h = HAL_DISPLAY_H;
int      g_commits = 0;
int      g_last_y0 = -1, g_last_y1 = -1;

/* ---- input ------------------------------------------------------------ */

uint32_t g_held = 0;                     /* bitmask over HalAction */
int      g_queued[32];                   /* FIFO of one-frame actions */
int      g_qhead = 0, g_qtail = 0;
HalPointer g_ptr = { -1, -1, 0, 0, 0, 0 };
float    g_scroll_x = 0.0f;              /* wheel delta, latched one frame */
float    g_scroll_y = 0.0f;
int      g_quit = 0;

/* ---- files ------------------------------------------------------------ */

char   g_root[512] = "spd_stub_data";
int    g_files_init = 0;
long   g_bytes_written = 0;

/* ---- audio ------------------------------------------------------------ */

int   g_audio_on = 1;
float g_audio_vol = 1.0f;
int   g_samples = 0;
int   g_pump_calls = 0;
int   g_pump_frames = 0;
char  g_music[512] = { 0 };
int   g_music_looping = 1;
int   g_music_completed = 0;
float g_music_gain = 1.0f;
int   g_samples_paused = 0;

/* ---- time ------------------------------------------------------------- */

uint64_t g_time_base = 0;
int      g_time_init = 0;

void set_root(const char* root) {
	if (!root) return;
	size_t n = strlen(root);
	if (n >= sizeof(g_root)) n = sizeof(g_root) - 1;
	memcpy(g_root, root, n);
	g_root[n] = 0;
}

} /* namespace */

/* ======================================================================
 * Display
 * ====================================================================== */

int hal_display_init(int w, int h) {
	if (w <= 0 || h <= 0) return HAL_ERR_INVAL;
	if (w > HAL_DISPLAY_W || h > HAL_DISPLAY_H) return HAL_ERR_INVAL;
	g_disp_w = w;
	g_disp_h = h;
	return HAL_OK;
}

void hal_display_shutdown(void) { /* nothing to release: g_fb is static */ }

void hal_display_caps(HalDisplayCaps* out) {
	if (!out) return;
	out->width = g_disp_w;
	out->height = g_disp_h;
	out->target_fps = 60;
	/* Deliberately NOT the full height: the renderer must size its strip
	 * buffer from this value, and tests must exercise multi-band commits. */
	out->band_height = 40;
	out->full_frame = 1;
	out->supports_vsync = 0;
	out->pixel_format = HAL_PF_RGB565;
	out->preferred_scale = 1;
}

int hal_display_commit_band(int y0, int y1, const uint16_t* rgb565) {
	if (y0 < 0 || y1 > g_disp_h || y0 >= y1) return HAL_ERR_INVAL;
	if (!rgb565) return HAL_ERR_INVAL;
	int rows = y1 - y0;
	memcpy(g_fb + (size_t)y0 * (size_t)g_disp_w, rgb565,
	       (size_t)rows * (size_t)g_disp_w * sizeof(uint16_t));
	g_commits++;
	g_last_y0 = y0;
	g_last_y1 = y1;
	return HAL_OK;
}

int hal_display_commit_frame(const uint16_t* rgb565) {
	return hal_display_commit_band(0, g_disp_h, rgb565);
}

int hal_display_present(void) { return HAL_OK; }

void hal_display_invalidate(int y0, int y1) { (void)y0; (void)y1; }

/* ======================================================================
 * Input
 * ====================================================================== */

int hal_input_poll(HalInputState* out) {
	if (!out) return HAL_ERR_INVAL;
	memset(out, 0, sizeof(*out));

	int n = 0;
	while (g_qhead != g_qtail && n < 8) {
		int a = g_queued[g_qhead];
		g_qhead = (g_qhead + 1) % 32;
		if (a > HAL_ACT_NONE && a < HAL_ACT_COUNT) {
			out->pressed[n++] = (uint8_t)a;
		}
	}
	out->pressed_count = n;

	out->held = g_held;
	out->pointer = g_ptr;
	/* Edges are one-shot: clear after reporting. */
	g_ptr.pressed = 0;
	g_ptr.released = 0;

	/* Wheel deltas are one-shot too: report and clear. */
	out->scroll_x = g_scroll_x;
	out->scroll_y = g_scroll_y;
	g_scroll_x = 0.0f;
	g_scroll_y = 0.0f;

	/* direction: derived from the held movement bits */
	int dx = 0, dy = 0;
	if (g_held & (1u << HAL_ACT_N))  dy -= 1;
	if (g_held & (1u << HAL_ACT_S))  dy += 1;
	if (g_held & (1u << HAL_ACT_W))  dx -= 1;
	if (g_held & (1u << HAL_ACT_E))  dx += 1;
	int d = HAL_ACT_NONE;
	if (dy < 0 && dx < 0) d = HAL_ACT_NW;
	else if (dy < 0 && dx > 0) d = HAL_ACT_NE;
	else if (dy > 0 && dx < 0) d = HAL_ACT_SW;
	else if (dy > 0 && dx > 0) d = HAL_ACT_SE;
	else if (dy < 0) d = HAL_ACT_N;
	else if (dy > 0) d = HAL_ACT_S;
	else if (dx < 0) d = HAL_ACT_W;
	else if (dx > 0) d = HAL_ACT_E;
	out->direction = (uint8_t)d;

	out->quit_requested = (uint8_t)(g_quit ? 1 : 0);
	g_quit = 0;
	return n;
}

int hal_input_push_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return HAL_ERR_INVAL;
	int next = (g_qtail + 1) % 32;
	if (next == g_qhead) return HAL_ERR_NOSPACE; /* queue full */
	g_queued[g_qtail] = action;
	g_qtail = next;
	return HAL_OK;
}

int hal_input_push_pointer(int x, int y, int down, int pressed, int released) {
	g_ptr.x = (int16_t)x;
	g_ptr.y = (int16_t)y;
	g_ptr.down = (uint8_t)(down ? 1 : 0);
	if (pressed) g_ptr.pressed = 1;
	if (released) g_ptr.released = 1;
	return HAL_OK;
}

int hal_input_push_scroll(float x, float y) {
	g_scroll_x += x;
	g_scroll_y += y;
	return HAL_OK;
}

const char* hal_action_name(int action) {
	static const char* kNames[HAL_ACT_COUNT] = {
		"none",
		"n", "s", "e", "w", "nw", "ne", "sw", "se",
		"wait_or_pickup",
		"inventory",
		"quickslot_1", "quickslot_2", "quickslot_3",
		"quickslot_4", "quickslot_5", "quickslot_6",
		"examine", "rest",
		"back", "confirm", "confirm_alt", "cycle",
		"zoom_in", "zoom_out", "hero_info", "journal", "menu",
		"tag_attack", "tag_action", "tag_loot", "tag_resume"
	};
	if (action < 0 || action >= HAL_ACT_COUNT) return "invalid";
	return kNames[action];
}

/* ======================================================================
 * Time
 * ====================================================================== */

uint64_t hal_time_ms(void) {
	if (!g_time_init) {
		g_time_init = 1;
		g_time_base = 0;
	}
	return g_time_base;
}

/* ======================================================================
 * Files — a real filesystem under g_root, so save/load paths are exercised.
 * ====================================================================== */

namespace {

bool is_abs(const char* p) {
	if (!p || !*p) return false;
	if (p[0] == '/' || p[0] == '\\') return true;
	return (p[1] == ':' && ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')));
}

/* Resolve a HAL path to a host path in `out`. Returns false on overflow. */
bool resolve(const char* path, char* out, size_t cap) {
	if (!path) return false;
	if (is_abs(path)) {
		size_t n = strlen(path);
		if (n >= cap) return false;
		memcpy(out, path, n + 1);
	} else {
		int n = snprintf(out, cap, "%s/%s", g_root, path);
		if (n < 0 || (size_t)n >= cap) return false;
	}
	/* normalise backslashes to forward slashes for the host */
	for (char* c = out; *c; ++c) if (*c == '\\') *c = '/';
	/* a trailing separator names the same entry; drop it (keep "/" and "X:/") */
	size_t len = strlen(out);
	while (len > 1 && out[len - 1] == '/' &&
	       !(len == 3 && out[1] == ':')) {
		out[--len] = 0;
	}
	return true;
}

FILE* open_host(const char* path, const char* mode) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return NULL;
	return fopen(hp, mode);
}

int mkdir_one(const char* host) {
#ifdef _WIN32
	return _mkdir(host) == 0 ? HAL_OK : HAL_ERR_IO;
#else
	return mkdir(host, 0755) == 0 ? HAL_OK : HAL_ERR_IO;
#endif
}

} /* namespace */

int hal_files_init(void) {
	if (g_files_init) return HAL_OK;
	g_files_init = 1;
	/* Make sure the root exists so relative writes work out of the box. */
	mkdir_one(g_root);
	return HAL_OK;
}

void hal_files_shutdown(void) { g_files_init = 0; }

const char* hal_files_root(void) {
	hal_files_init();
	return g_root;
}

int hal_files_exists(const char* path) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return 0;
#ifdef _WIN32
	/* fopen() cannot open a directory on Windows; the real HAL uses stat(). */
	return GetFileAttributesA(hp) != INVALID_FILE_ATTRIBUTES ? 1 : 0;
#else
	struct stat st;
	return stat(hp, &st) == 0 ? 1 : 0;
#endif
}

int32_t hal_files_size(const char* path) {
	FILE* f = open_host(path, "rb");
	if (!f) return HAL_ERR_NOENT;
	if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return HAL_ERR_IO; }
	long n = ftell(f);
	fclose(f);
	if (n < 0) return HAL_ERR_IO;
	return (int32_t)n;
}

int32_t hal_files_read(const char* path, void* buf, int32_t cap) {
	if (!buf || cap < 0) return HAL_ERR_INVAL;
	FILE* f = open_host(path, "rb");
	if (!f) return HAL_ERR_NOENT;
	size_t got = fread(buf, 1, (size_t)cap, f);
	int err = ferror(f);
	fclose(f);
	if (err) return HAL_ERR_IO;
	return (int32_t)got;
}

int32_t hal_files_write(const char* path, const void* buf, int32_t len) {
	if (!buf || len < 0) return HAL_ERR_INVAL;
	FILE* f = open_host(path, "wb");
	if (!f) return HAL_ERR_IO;
	size_t put = fwrite(buf, 1, (size_t)len, f);
	int err = ferror(f);
	fclose(f);
	if (err || put != (size_t)len) return HAL_ERR_IO;
	g_bytes_written += (long)put;
	return (int32_t)put;
}

struct HalFile {
	FILE* fp;
};

HalFile* hal_files_open(const char* path, const char* mode) {
	if (!mode) return NULL;
	FILE* f = open_host(path, mode);
	if (!f) return NULL;
	HalFile* h = (HalFile*)malloc(sizeof(HalFile));
	if (!h) { fclose(f); return NULL; }
	h->fp = f;
	return h;
}

int32_t hal_files_read_at(HalFile* f, void* buf, int32_t len) {
	if (!f || !buf || len < 0) return HAL_ERR_INVAL;
	size_t got = fread(buf, 1, (size_t)len, f->fp);
	if (ferror(f->fp)) return HAL_ERR_IO;
	return (int32_t)got;
}

int32_t hal_files_write_at(HalFile* f, const void* buf, int32_t len) {
	if (!f || !buf || len < 0) return HAL_ERR_INVAL;
	size_t put = fwrite(buf, 1, (size_t)len, f->fp);
	if (put != (size_t)len) return HAL_ERR_IO;
	g_bytes_written += (long)put;
	return (int32_t)put;
}

int64_t hal_files_seek(HalFile* f, int64_t offset, int whence) {
	if (!f) return HAL_ERR_INVAL;
	int w = (whence == 1) ? SEEK_CUR : (whence == 2) ? SEEK_END : SEEK_SET;
	if (fseek(f->fp, (long)offset, w) != 0) return HAL_ERR_IO;
	return (int64_t)ftell(f->fp);
}

int64_t hal_files_tell(HalFile* f) {
	if (!f) return HAL_ERR_INVAL;
	return (int64_t)ftell(f->fp);
}

int hal_files_flush(HalFile* f) {
	if (!f) return HAL_ERR_INVAL;
	return fflush(f->fp) == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_close(HalFile* f) {
	if (!f) return HAL_OK;
	int rc = fclose(f->fp);
	free(f);
	return rc == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_mkdir(const char* path) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	if (hal_files_exists(path)) return HAL_ERR_EXISTS;
	return mkdir_one(hp);
}

int hal_files_mkdirs(const char* path) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	for (char* c = hp + 1; *c; ++c) {
		if (*c == '/') {
			*c = 0;
			mkdir_one(hp);
			*c = '/';
		}
	}
	mkdir_one(hp);
	return HAL_OK;
}

int hal_files_remove(const char* path) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	if (!hal_files_exists(path)) return HAL_ERR_NOENT;
	return remove(hp) == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_rmdir(const char* path) {
	char hp[1024];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
#ifdef _WIN32
	return _rmdir(hp) == 0 ? HAL_OK : HAL_ERR_IO;
#else
	return rmdir(hp) == 0 ? HAL_OK : HAL_ERR_IO;
#endif
}

int hal_files_rename(const char* from, const char* to) {
	char a[1024], b[1024];
	if (!resolve(from, a, sizeof(a)) || !resolve(to, b, sizeof(b))) return HAL_ERR_INVAL;
	return rename(a, b) == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_list(const char* dir, HalDirVisitor visit, void* user) {
	if (!visit) return HAL_ERR_INVAL;
	char hp[1024];
	if (!resolve(dir, hp, sizeof(hp))) return HAL_ERR_INVAL;

	char prefix[1100];
	size_t hp_len = strlen(hp);
	if (hp_len && (hp[hp_len - 1] == '/' || hp[hp_len - 1] == '\\')) {
		snprintf(prefix, sizeof(prefix), "%s*", hp);
	} else {
		snprintf(prefix, sizeof(prefix), "%s/*", hp);
	}

#ifdef _WIN32
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA(prefix, &fd);
	if (h == INVALID_HANDLE_VALUE) return HAL_ERR_NOENT;
	do {
		if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
		HalDirEntry e;
		memset(&e, 0, sizeof(e));
		size_t n = strlen(fd.cFileName);
		if (n >= sizeof(e.name)) n = sizeof(e.name) - 1;
		memcpy(e.name, fd.cFileName, n);
		e.is_dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
		e.size = (uint32_t)fd.nFileSizeLow;
		if (visit(user, &e) != 0) break;
	} while (FindNextFileA(h, &fd));
	FindClose(h);
#else
	DIR* d = opendir(hp);
	if (!d) return HAL_ERR_NOENT;
	struct dirent* de;
	while ((de = readdir(d)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		HalDirEntry e;
		memset(&e, 0, sizeof(e));
		size_t n = strlen(de->d_name);
		if (n >= sizeof(e.name)) n = sizeof(e.name) - 1;
		memcpy(e.name, de->d_name, n);
		/* stat is the portable source for both fields: d_type can be
		 * DT_UNKNOWN and never carries a size, while callers (e.g.
		 * FileUtils::cleanTempFiles) treat size == 0 as an empty file. */
		char child[1200];
		snprintf(child, sizeof(child), "%s/%s", hp, de->d_name);
		struct stat st;
		if (stat(child, &st) == 0) {
			e.is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
			e.size = (uint32_t)st.st_size;
		}
		if (visit(user, &e) != 0) break;
	}
	closedir(d);
#endif
	return HAL_OK;
}

/* ======================================================================
 * Audio — silence with accounting
 * ====================================================================== */

int32_t hal_audio_play_sample(int32_t id, float vol, float pitch) {
	if (!g_audio_on) return HAL_ERR_UNSUPPORTED;
	if (id < 0) return HAL_ERR_INVAL;
	if (vol <= 0.0f) return HAL_ERR_INVAL;
	(void)pitch;
	/* No real voices: always succeeds so game logic is never gated on audio.
	 * The handle is just a rotating id; tests use hal_stub_sample_count(). */
	return (int32_t)(g_samples++ % HAL_AUDIO_MAX_VOICES);
}

/* No real sample bank in the stub: loading is honestly unsupported, which
 * leaves every id silent while play_sample() keeps its accounting. */
int hal_audio_load_sample(int32_t id, const char* path) {
	(void)id;
	(void)path;
	return HAL_ERR_UNSUPPORTED;
}

int hal_audio_music_stream_open(const char* path) {
	if (!path) { g_music[0] = 0; g_music_completed = 0; return HAL_OK; }
	size_t n = strlen(path);
	if (n >= sizeof(g_music)) return HAL_ERR_INVAL;
	memcpy(g_music, path, n + 1);
	g_music_completed = 0;  /* a new stream has not ended yet */
	return HAL_OK;
}

int hal_audio_music_stop(void) {
	g_music[0] = 0;
	g_music_completed = 0;
	return HAL_OK;
}

int hal_audio_music_set_looping(int looping) {
	g_music_looping = looping ? 1 : 0;
	return HAL_OK;
}

/* The music has no data to run out of in the stub, so completion is injected
 * by the test hook hal_stub_complete_music() below and gated on looping here:
 * a looping stream wraps and never reports completion. */
int hal_audio_music_completed(void) {
	if (!g_music_completed) return 0;
	g_music_completed = 0;  /* one-shot event (hal.h) */
	return g_music_looping ? 0 : 1;
}

int hal_audio_music_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f;  /* also clamps NaN */
	if (vol > 1.0f) vol = 1.0f;
	g_music_gain = vol;
	return HAL_OK;
}

float hal_audio_music_volume(void) { return g_music_gain; }

int hal_audio_pause_samples(int paused) {
	g_samples_paused = paused ? 1 : 0;
	return HAL_OK;
}

int hal_audio_samples_paused(void) { return g_samples_paused; }

int hal_audio_unload_sample(int32_t id) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return HAL_ERR_INVAL;
	/* The stub has no sample bank (load_sample is unsupported), so there is
	 * never anything to unload. */
	return HAL_ERR_NOENT;
}

int hal_audio_pump(int16_t* out, int frames) {
	if (!out || frames < 0) return HAL_ERR_INVAL;
	g_pump_calls++;
	g_pump_frames = frames;
	memset(out, 0, (size_t)frames * sizeof(int16_t));
	return frames;
}

void hal_audio_set_enabled(int enabled) { g_audio_on = enabled ? 1 : 0; }
int  hal_audio_enabled(void) { return g_audio_on; }

void hal_audio_set_volume(float vol) {
	if (vol < 0.0f) vol = 0.0f;
	if (vol > 1.0f) vol = 1.0f;
	g_audio_vol = vol;
}
float hal_audio_volume(void) { return g_audio_vol; }
void hal_audio_shutdown(void) {
	g_music[0] = 0;
	g_music_completed = 0;
	g_music_looping = 1;
	g_music_gain = 1.0f;
	g_samples_paused = 0;
	g_audio_on = 0;
}

/* ======================================================================
 * Lifecycle + identity
 * ====================================================================== */

int hal_init_all(int w, int h) {
	int rc = hal_display_init(w, h);
	if (rc != HAL_OK) return rc;
	rc = hal_files_init();
	if (rc != HAL_OK) return rc;
	hal_audio_set_enabled(1);
	return HAL_OK;
}

void hal_shutdown_all(void) {
	hal_audio_shutdown();
	hal_files_shutdown();
	hal_display_shutdown();
}

const char* hal_backend_name(void) { return "stub"; }

/* ======================================================================
 * Test hooks (declared in hal_stub.h)
 * ====================================================================== */

uint16_t* hal_stub_fb(void) { return g_fb; }

int hal_stub_commit_count(void) { return g_commits; }

int hal_stub_last_band(int* y0, int* y1) {
	if (y0) *y0 = g_last_y0;
	if (y1) *y1 = g_last_y1;
	return g_commits;
}

void hal_stub_reset_display(void) {
	memset(g_fb, 0, sizeof(g_fb));
	g_commits = 0;
	g_last_y0 = -1;
	g_last_y1 = -1;
}

void hal_stub_reset_input(void) {
	g_held = 0;
	g_qhead = g_qtail = 0;
	memset(&g_ptr, 0, sizeof(g_ptr));
	g_ptr.x = -1;
	g_ptr.y = -1;
	g_scroll_x = 0.0f;
	g_scroll_y = 0.0f;
	g_quit = 0;
}

void hal_stub_set_held(int action, int held) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return;
	if (held) g_held |= (1u << action);
	else      g_held &= ~(1u << action);
}

void hal_stub_tap(int action) { hal_input_push_action(action); }

void hal_stub_set_pointer(int x, int y, int down) {
	if (down && !g_ptr.down) g_ptr.pressed = 1;
	if (!down && g_ptr.down) g_ptr.released = 1;
	g_ptr.x = (int16_t)x;
	g_ptr.y = (int16_t)y;
	g_ptr.down = (uint8_t)(down ? 1 : 0);
}

void hal_stub_scroll(float x, float y) { hal_input_push_scroll(x, y); }

void hal_stub_request_quit(void) { g_quit = 1; }

const char* hal_stub_files_reset(const char* name) {
	if (name && *name) set_root(name);
	g_files_init = 1;
	mkdir_one(g_root);
	return g_root;
}

long hal_stub_bytes_written(void) { return g_bytes_written; }

int hal_stub_sample_count(void) { return g_samples; }
int hal_stub_pump_calls(void) { return g_pump_calls; }
int hal_stub_last_pump_frames(void) { return g_pump_frames; }
const char* hal_stub_music_path(void) { return g_music; }

/* Wave 65 lane C: inject the end of the current music track. The query in
 * hal_audio_music_completed() reports it once, and only when the stream is
 * not looping. (Declared by the tests that use it; hal_stub.h is owned
 * elsewhere this wave. The C linkage matches the rest of the stub hooks.) */
extern "C" void hal_stub_complete_music(void) { g_music_completed = 1; }

void hal_stub_advance_ms(uint64_t delta) { g_time_base += delta; }
void hal_stub_reset_time(void) { g_time_base = 0; g_time_init = 1; }
