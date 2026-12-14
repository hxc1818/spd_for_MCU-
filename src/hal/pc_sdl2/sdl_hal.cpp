/* pc_sdl2 backend - display, input, audio, time and lifecycle (hal.h groups
 * 1, 2, 4, 5). The Files group lives in hal_files_pc.cpp so the two halves can
 * fail independently.
 *
 * No exceptions, no RTTI. Every SDL call is checked: a machine without a video
 * driver (CI, SDL_VIDEODRIVER=dummy, a broken window system) still gets a
 * working headless framebuffer, so --selftest and --frames terminate cleanly
 * instead of crashing.
 */
#include "hal/hal.h"

#include <SDL.h>

#include <stdlib.h>
#include <string.h>

namespace {

/* ======================================================================
 * Display
 * ====================================================================== */

SDL_Window*   g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
SDL_Texture*  g_texture = nullptr;
uint16_t*     g_fb = nullptr;

int g_disp_w = HAL_DISPLAY_W;
int g_disp_h = HAL_DISPLAY_H;
int g_disp_init = 0;
int g_headless = 1;   /* no window/renderer: draw into g_fb only */
int g_vsync = 0;
int g_sdl_init = 0;

int g_dirty_y0 = 0;
int g_dirty_y1 = 0;

/* Initialise SDL once. Video is attempted first; if it is unavailable we keep
 * the timer (and therefore hal_time_ms) alive and run headless. */
int ensure_sdl(void) {
	if (g_sdl_init) return 1;
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0) {
		g_sdl_init = 1;
		return 1;
	}
	SDL_ClearError();
	if (SDL_Init(SDL_INIT_TIMER) == 0) {
		g_sdl_init = 1;
		return 1;
	}
	return 0;
}

/* ======================================================================
 * Input
 * ====================================================================== */

const int kQueueCap = 32;
int g_queue[kQueueCap];
int g_qhead = 0;
int g_qtail = 0;

uint32_t g_held = 0;
/* Actions released since the last poll. They stay in the reported held mask
 * for one poll so a press+release inside a single frame still produces a
 * keyUp in the game instead of leaving the action stuck. */
uint32_t g_release_pending = 0;
uint8_t  g_action_refs[HAL_ACT_COUNT];
uint8_t  g_key_action[SDL_NUM_SCANCODES];
HalPointer g_ptr = { -1, -1, 0, 0, 0, 0 };
int g_quit = 0;

void queue_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return;
	int next = (g_qtail + 1) % kQueueCap;
	if (next == g_qhead) return; /* ring full: drop the newest press */
	g_queue[g_qtail] = action;
	g_qtail = next;
}

int action_for_key(SDL_Keycode key, SDL_Keymod mod) {
	switch (key) {
		case SDLK_w:
		case SDLK_UP:
			return HAL_ACT_N;
		case SDLK_s:
		case SDLK_DOWN:
			return HAL_ACT_S;
		case SDLK_a:
		case SDLK_LEFT:
			return HAL_ACT_W;
		case SDLK_d:
		case SDLK_RIGHT:
			return HAL_ACT_E;

		case SDLK_SPACE:
			return HAL_ACT_WAIT_OR_PICKUP;

		case SDLK_RETURN:
		case SDLK_KP_ENTER:
			return (mod & KMOD_SHIFT) ? HAL_ACT_CONFIRM_ALT : HAL_ACT_CONFIRM;
		case SDLK_ESCAPE:
			return HAL_ACT_BACK;
		case SDLK_TAB:
			return HAL_ACT_CYCLE;

		case SDLK_1:
		case SDLK_KP_1:
			return HAL_ACT_QUICKSLOT_1;
		case SDLK_2:
		case SDLK_KP_2:
			return HAL_ACT_QUICKSLOT_2;
		case SDLK_3:
		case SDLK_KP_3:
			return HAL_ACT_QUICKSLOT_3;
		case SDLK_4:
		case SDLK_KP_4:
			return HAL_ACT_QUICKSLOT_4;
		case SDLK_5:
		case SDLK_KP_5:
			return HAL_ACT_QUICKSLOT_5;
		case SDLK_6:
		case SDLK_KP_6:
			return HAL_ACT_QUICKSLOT_6;

		case SDLK_i:
			return HAL_ACT_INVENTORY;
		case SDLK_e:
			return HAL_ACT_EXAMINE;
		case SDLK_r:
			return HAL_ACT_REST;
		case SDLK_z:
			return HAL_ACT_ZOOM_IN;
		case SDLK_x:
			return HAL_ACT_ZOOM_OUT;
		case SDLK_m:
			return HAL_ACT_MENU;
		case SDLK_j:
			return HAL_ACT_JOURNAL;
		case SDLK_h:
			return HAL_ACT_HERO_INFO;

		default:
			return HAL_ACT_NONE;
	}
}

/* Window pixels -> framebuffer pixels, so a 2x window still reports 0..479. */
void window_to_logical(int wx, int wy, int* lx, int* ly) {
	int ww = 0;
	int wh = 0;
	if (g_window) SDL_GetWindowSize(g_window, &ww, &wh);
	if (ww > 0 && wh > 0) {
		wx = (int)((long)wx * g_disp_w / ww);
		wy = (int)((long)wy * g_disp_h / wh);
	}
	if (wx < 0) wx = 0;
	if (wy < 0) wy = 0;
	if (wx >= g_disp_w) wx = g_disp_w - 1;
	if (wy >= g_disp_h) wy = g_disp_h - 1;
	*lx = wx;
	*ly = wy;
}

void on_key_down(const SDL_KeyboardEvent& key) {
	if (key.repeat) return;
	int sc = (int)key.keysym.scancode;
	if (sc < 0 || sc >= SDL_NUM_SCANCODES) return;
	if (g_key_action[sc] != HAL_ACT_NONE) return; /* already pressed */

	int act = action_for_key(key.keysym.sym, (SDL_Keymod)key.keysym.mod);
	if (act == HAL_ACT_NONE) return;
	g_key_action[sc] = (uint8_t)act;
	g_action_refs[act]++;
	g_held |= (1u << act);
	queue_action(act);
}

void on_key_up(const SDL_KeyboardEvent& key) {
	int sc = (int)key.keysym.scancode;
	if (sc < 0 || sc >= SDL_NUM_SCANCODES) return;
	int act = g_key_action[sc];
	if (act == HAL_ACT_NONE) return;
	g_key_action[sc] = (uint8_t)HAL_ACT_NONE;
	if (g_action_refs[act] > 0) g_action_refs[act]--;
	if (g_action_refs[act] == 0) {
		g_held &= ~(1u << act);
		g_release_pending |= (1u << act);
	}
}

void on_mouse_button(const SDL_MouseButtonEvent& b, int down) {
	if (b.button != SDL_BUTTON_LEFT) return;
	int x = 0;
	int y = 0;
	window_to_logical(b.x, b.y, &x, &y);
	g_ptr.x = (int16_t)x;
	g_ptr.y = (int16_t)y;
	if (down) {
		if (!g_ptr.down) g_ptr.pressed = 1;
		g_ptr.down = 1;
	} else {
		if (g_ptr.down) g_ptr.released = 1;
		g_ptr.down = 0;
	}
}

void on_mouse_motion(const SDL_MouseMotionEvent& m) {
	int x = 0;
	int y = 0;
	window_to_logical(m.x, m.y, &x, &y);
	g_ptr.x = (int16_t)x;
	g_ptr.y = (int16_t)y;
}

void handle_event(const SDL_Event& e) {
	switch (e.type) {
		case SDL_QUIT:
			g_quit = 1;
			break;
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_CLOSE) g_quit = 1;
			break;
		case SDL_KEYDOWN:
			on_key_down(e.key);
			break;
		case SDL_KEYUP:
			on_key_up(e.key);
			break;
		case SDL_MOUSEBUTTONDOWN:
			on_mouse_button(e.button, 1);
			break;
		case SDL_MOUSEBUTTONUP:
			on_mouse_button(e.button, 0);
			break;
		case SDL_MOUSEMOTION:
			on_mouse_motion(e.motion);
			break;
		default:
			break;
	}
}

void pump_events(void) {
	if (!g_sdl_init) return;
	if (!SDL_WasInit(SDL_INIT_VIDEO)) return;
	SDL_Event e;
	while (SDL_PollEvent(&e)) handle_event(e);
}

/* ======================================================================
 * Audio
 * ====================================================================== */

int g_audio_enabled = 1;
float g_audio_volume = 1.0f;
int g_audio_voices = 0;
char g_music_path[512];

/* ======================================================================
 * Action names
 * ====================================================================== */

const char* const kActionNames[HAL_ACT_COUNT] = {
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

void reset_input_state(void) {
	g_held = 0;
	g_release_pending = 0;
	memset(g_action_refs, 0, sizeof(g_action_refs));
	memset(g_key_action, 0, sizeof(g_key_action));
	g_qhead = 0;
	g_qtail = 0;
	g_ptr.pressed = 0;
	g_ptr.released = 0;
	g_ptr.down = 0;
	g_quit = 0;
}

} /* namespace */

/* ======================================================================
 * Display
 * ====================================================================== */

int hal_display_init(int w, int h) {
	if (w <= 0 || h <= 0) return HAL_ERR_INVAL;
	if (g_disp_init) hal_display_shutdown();

	g_disp_w = w;
	g_disp_h = h;
	g_fb = (uint16_t*)calloc((size_t)w * (size_t)h, sizeof(uint16_t));
	if (!g_fb) {
		g_disp_w = HAL_DISPLAY_W;
		g_disp_h = HAL_DISPLAY_H;
		return HAL_ERR_NOMEM;
	}
	g_dirty_y0 = 0;
	g_dirty_y1 = h;
	g_headless = 1;
	g_vsync = 0;

	if (ensure_sdl()) {
		if (!SDL_WasInit(SDL_INIT_VIDEO)) {
			SDL_InitSubSystem(SDL_INIT_VIDEO);
		}
		if (SDL_WasInit(SDL_INIT_VIDEO)) {
			const char* driver = SDL_GetCurrentVideoDriver();
			const char* env = getenv("SDL_VIDEODRIVER");
			const int dummy =
			    (driver && strcmp(driver, "dummy") == 0) ||
			    (env && strcmp(env, "dummy") == 0);
			if (!dummy) {
				g_window = SDL_CreateWindow(
				    "Shattered Pixel Dungeon",
				    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
				    w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
			}
			if (g_window) {
				g_renderer = SDL_CreateRenderer(
				    g_window, -1,
				    SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
				if (!g_renderer) {
					g_renderer = SDL_CreateRenderer(
					    g_window, -1, SDL_RENDERER_SOFTWARE);
				}
				if (!g_renderer) {
					g_renderer = SDL_CreateRenderer(g_window, -1, 0);
				}
			}
			if (g_renderer) {
				SDL_RendererInfo info;
				if (SDL_GetRendererInfo(g_renderer, &info) == 0) {
					g_vsync = (info.flags & SDL_RENDERER_PRESENTVSYNC) ? 1 : 0;
				}
				SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
				g_texture = SDL_CreateTexture(
				    g_renderer, SDL_PIXELFORMAT_RGB565,
				    SDL_TEXTUREACCESS_STREAMING, w, h);
				if (g_texture) {
					SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
					g_headless = 0;
				}
			}
		}
	}

	g_disp_init = 1;
	return HAL_OK;
}

void hal_display_shutdown(void) {
	if (g_texture) {
		SDL_DestroyTexture(g_texture);
		g_texture = nullptr;
	}
	if (g_renderer) {
		SDL_DestroyRenderer(g_renderer);
		g_renderer = nullptr;
	}
	if (g_window) {
		SDL_DestroyWindow(g_window);
		g_window = nullptr;
	}
	free(g_fb);
	g_fb = nullptr;
	g_disp_init = 0;
	g_headless = 1;
	g_vsync = 0;
	g_disp_w = HAL_DISPLAY_W;
	g_disp_h = HAL_DISPLAY_H;
}

void hal_display_caps(HalDisplayCaps* out) {
	if (!out) return;
	memset(out, 0, sizeof(*out));
	out->width = g_disp_w;
	out->height = g_disp_h;
	out->target_fps = 60;
	out->band_height = g_disp_h;
	out->full_frame = 1;
	out->supports_vsync = g_vsync;
	out->pixel_format = HAL_PF_RGB565;
	out->preferred_scale = 1;
}

int hal_display_commit_band(int y0, int y1, const uint16_t* rgb565) {
	if (!g_disp_init || !g_fb) return HAL_ERR_UNSUPPORTED;
	if (y0 < 0 || y1 > g_disp_h || y0 >= y1 || !rgb565) return HAL_ERR_INVAL;

	const size_t pitch = (size_t)g_disp_w;
	const size_t bytes = (size_t)(y1 - y0) * pitch * sizeof(uint16_t);
	memcpy(g_fb + (size_t)y0 * pitch, rgb565, bytes);

	if (!g_headless && g_texture) {
		SDL_Rect r;
		r.x = 0;
		r.y = y0;
		r.w = g_disp_w;
		r.h = y1 - y0;
		if (SDL_UpdateTexture(g_texture, &r, rgb565,
		                      g_disp_w * (int)sizeof(uint16_t)) != 0) {
			return HAL_ERR_IO;
		}
	}

	if (y0 < g_dirty_y0) g_dirty_y0 = y0;
	if (y1 > g_dirty_y1) g_dirty_y1 = y1;
	return HAL_OK;
}

int hal_display_commit_frame(const uint16_t* rgb565) {
	if (!g_disp_init) return HAL_ERR_UNSUPPORTED;
	return hal_display_commit_band(0, g_disp_h, rgb565);
}

int hal_display_present(void) {
	if (!g_disp_init) return HAL_ERR_UNSUPPORTED;
	if (g_sdl_init && SDL_WasInit(SDL_INIT_VIDEO)) SDL_PumpEvents();
	if (g_headless || !g_renderer || !g_texture) {
		g_dirty_y0 = g_disp_h;
		g_dirty_y1 = 0;
		return HAL_OK;
	}

	SDL_RenderClear(g_renderer);
	SDL_RenderCopy(g_renderer, g_texture, nullptr, nullptr);
	SDL_RenderPresent(g_renderer);
	g_dirty_y0 = g_disp_h;
	g_dirty_y1 = 0;
	return HAL_OK;
}

void hal_display_invalidate(int y0, int y1) {
	if (y0 < 0) y0 = 0;
	if (y1 > g_disp_h) y1 = g_disp_h;
	if (y0 >= y1) return;
	if (y0 < g_dirty_y0) g_dirty_y0 = y0;
	if (y1 > g_dirty_y1) g_dirty_y1 = y1;
}

/* ======================================================================
 * Input
 * ====================================================================== */

int hal_input_poll(HalInputState* out) {
	if (!out) return HAL_ERR_INVAL;
	memset(out, 0, sizeof(*out));

	pump_events();

	int n = 0;
	while (g_qhead != g_qtail && n < 8) {
		int a = g_queue[g_qhead];
		g_qhead = (g_qhead + 1) % kQueueCap;
		if (a > HAL_ACT_NONE && a < HAL_ACT_COUNT) {
			out->pressed[n++] = (uint8_t)a;
		}
	}
	out->pressed_count = n;

	const uint32_t held = g_held | g_release_pending;
	out->held = held;
	g_release_pending = 0;
	out->pointer = g_ptr;
	/* Edges are one-shot: clear after reporting. */
	g_ptr.pressed = 0;
	g_ptr.released = 0;

	int dx = 0;
	int dy = 0;
	if (held & (1u << HAL_ACT_N)) dy -= 1;
	if (held & (1u << HAL_ACT_S)) dy += 1;
	if (held & (1u << HAL_ACT_W)) dx -= 1;
	if (held & (1u << HAL_ACT_E)) dx += 1;
	int dir = HAL_ACT_NONE;
	if (dy < 0 && dx < 0) dir = HAL_ACT_NW;
	else if (dy < 0 && dx > 0) dir = HAL_ACT_NE;
	else if (dy > 0 && dx < 0) dir = HAL_ACT_SW;
	else if (dy > 0 && dx > 0) dir = HAL_ACT_SE;
	else if (dy < 0) dir = HAL_ACT_N;
	else if (dy > 0) dir = HAL_ACT_S;
	else if (dx < 0) dir = HAL_ACT_W;
	else if (dx > 0) dir = HAL_ACT_E;
	out->direction = (uint8_t)dir;

	out->quit_requested = (uint8_t)(g_quit ? 1 : 0);
	g_quit = 0;
	return n;
}

int hal_input_push_action(int action) {
	if (action <= HAL_ACT_NONE || action >= HAL_ACT_COUNT) return HAL_ERR_INVAL;
	int next = (g_qtail + 1) % kQueueCap;
	if (next == g_qhead) return HAL_ERR_NOSPACE;
	g_queue[g_qtail] = action;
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

const char* hal_action_name(int action) {
	if (action < 0 || action >= HAL_ACT_COUNT) return "invalid";
	return kActionNames[action];
}

/* ======================================================================
 * Time
 * ====================================================================== */

uint64_t hal_time_ms(void) {
#if defined(SDL_VERSION_ATLEAST) && SDL_VERSION_ATLEAST(2, 0, 18)
	return (uint64_t)SDL_GetTicks64();
#else
	return (uint64_t)SDL_GetTicks();
#endif
}

/* ======================================================================
 * Audio
 * ====================================================================== */

int32_t hal_audio_play_sample(int32_t id, float vol, float pitch) {
	if (!g_audio_enabled || !(g_audio_volume > 0.0f)) return HAL_ERR_UNSUPPORTED;
	if (id < 0) return HAL_ERR_INVAL;
	if (!(vol > 0.0f)) return HAL_ERR_INVAL; /* also rejects NaN */
	(void)pitch;
	const int32_t handle = (int32_t)(g_audio_voices % HAL_AUDIO_MAX_VOICES);
	g_audio_voices++;
	return handle;
}

int hal_audio_music_stream_open(const char* path) {
	if (!path) return hal_audio_music_stop();
	const size_t n = strlen(path);
	if (n >= sizeof(g_music_path)) return HAL_ERR_INVAL;
	memcpy(g_music_path, path, n + 1);
	return HAL_OK;
}

int hal_audio_music_stop(void) {
	g_music_path[0] = 0;
	return HAL_OK;
}

int hal_audio_pump(int16_t* out, int frames) {
	if (!out || frames < 0) return HAL_ERR_INVAL;
	/* No decoded sample data exists yet: always silence, never block. */
	memset(out, 0, (size_t)frames * sizeof(int16_t));
	return frames;
}

void hal_audio_set_enabled(int enabled) { g_audio_enabled = enabled ? 1 : 0; }
int  hal_audio_enabled(void) { return g_audio_enabled; }

void hal_audio_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f; /* also clamps NaN */
	if (vol > 1.0f) vol = 1.0f;
	g_audio_volume = vol;
}
float hal_audio_volume(void) { return g_audio_volume; }

void hal_audio_shutdown(void) {
	g_music_path[0] = 0;
	g_audio_enabled = 0;
	g_audio_voices = 0;
}

/* ======================================================================
 * Lifecycle + identity
 * ====================================================================== */

int hal_init_all(int w, int h) {
	int rc = hal_files_init();
	if (rc != HAL_OK) return rc;
	rc = hal_display_init(w, h);
	if (rc != HAL_OK) return rc;
	hal_audio_set_enabled(1);
	return HAL_OK;
}

void hal_shutdown_all(void) {
	hal_audio_shutdown();
	hal_files_shutdown();
	hal_display_shutdown();
	reset_input_state();
	if (g_sdl_init) {
		SDL_Quit();
		g_sdl_init = 0;
	}
}

const char* hal_backend_name(void) { return "pc_sdl2"; }
