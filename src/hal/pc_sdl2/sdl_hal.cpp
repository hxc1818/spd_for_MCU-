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
#include "hal/pc_sdl2/audio_mix.h"
#include "hal/pc_sdl2/hal_pc_internal.h"

#include <SDL.h>

#include <mutex>
#include <stdio.h>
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
/* Wheel delta accumulated since the last poll (HalInputState.scroll_*). */
float g_scroll_x = 0.0f;
float g_scroll_y = 0.0f;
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
		case SDL_MOUSEWHEEL: {
			/* Not an action press: the wheel only feeds scroll_x/scroll_y. */
			float sx = (float)e.wheel.x;
			float sy = (float)e.wheel.y;
#if SDL_VERSION_ATLEAST(2, 0, 4)
			if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
				sx = -sx;
				sy = -sy;
			}
#endif
			g_scroll_x += sx;
			g_scroll_y += sy;
			break;
		}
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

// One-shot voices play from the sample bank below. The bank is filled by
// hal_audio_load_sample() (the game registers its sound table at boot) and is
// indexed by the same id hal_audio_play_sample() receives. An id with no PCM
// is silence: there is deliberately no synthesized fallback tone, so a
// missing asset can never masquerade as a played sound.

// One-shot voice. `pos` is a fractional source frame; `step` is source frames
// per HAL output frame (file rate + pitch).
struct Voice {
	int      active;
	uint32_t serial;     // monotonically increasing; oldest voice is stolen
	int32_t  sample_id;  // looked up in g_sample_bank every frame
	double   pos;
	double   step;
	int32_t  played;     // output frames since the attack (fade-in)
	float    gain;       // per-sample volume, 0..1
};

Voice g_voices[HAL_AUDIO_MAX_VOICES];
uint32_t g_voice_serial = 0;

// Static PCM bank: one decoded mono sample per id, owned here until
// hal_audio_shutdown(). g_sample_missing_warned keeps the debug log to one
// line per id instead of one per shot.
spd::hal::pc_audio::SamplePcm g_sample_bank[HAL_AUDIO_MAX_SAMPLES];
uint8_t g_sample_missing_warned[HAL_AUDIO_MAX_SAMPLES];

// Guards every mixer field above plus the music stream, master state and the
// device id. The SDL device is opened in QUEUE mode (no callback), so no SDL
// audio thread ever touches this state; the lock exists only so two game-side
// callers cannot race, and pump's hold time is one chunk mix + queue copy.
std::mutex g_audio_lock;
spd::hal::pc_audio::MusicStream g_music;
SDL_AudioDeviceID g_audio_dev = 0;
int g_audio_dev_tried = 0;
int g_audio_enabled = 1;
float g_audio_volume = 1.0f;
// Music stream settings (hal.h): looping survives open/stop like libGDX's
// Music.setLooping, the gain is a per-source mixer level (the fade envelope),
// and the voice pause freezes one-shot samples without touching music.
int g_music_looping = 1;
float g_music_gain = 1.0f;
int g_samples_paused = 0;

// Stack-bounded mixing chunk: hal_audio_pump() may be asked for any frame
// count, but it always mixes in pieces this large.
const int kPumpChunkFrames = 512;
// Backlog cap for the SDL queue, in bytes (~186 ms). Without it an uncapped
// game loop feeds the queue faster than the device drains it and audio drifts
// seconds behind the action. When the cap is hit the new chunk is dropped;
// the device keeps playing what it already has.
const Uint32 kMaxQueuedBytes = 4096 * (Uint32)sizeof(int16_t);

// Open the SDL audio device on first use. Failure is not fatal: the mixer
// still runs and hal_audio_pump() still returns real PCM, it just goes
// nowhere (headless CI, no sound card).
void ensure_audio_device(void) {
	if (g_audio_dev || g_audio_dev_tried) return;
	g_audio_dev_tried = 1;
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
		SDL_ClearError();
		return;
	}
	SDL_AudioSpec want;
	SDL_zero(want);
	want.freq = HAL_AUDIO_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 1;
	want.samples = 1024;
	want.callback = nullptr;
	want.userdata = nullptr;

	SDL_AudioSpec have;
	SDL_zero(have);
	g_audio_dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
	if (!g_audio_dev) return;
	// The queued PCM is in the requested format, so an inexact device would
	// play it at the wrong speed/pitch. Refuse it and stay silent instead.
	if (have.freq != want.freq || have.format != want.format ||
	    have.channels != 1) {
		SDL_CloseAudioDevice(g_audio_dev);
		g_audio_dev = 0;
		return;
	}
	SDL_PauseAudioDevice(g_audio_dev, 0);
}

void stop_all_voices(void) {
	memset(g_voices, 0, sizeof(g_voices));
}

int32_t start_voice(int32_t id, float vol, float pitch) {
	if (!g_audio_enabled || !(g_audio_volume > 0.0f)) return HAL_ERR_UNSUPPORTED;
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return HAL_ERR_INVAL;
	if (!(vol > 0.0f)) return HAL_ERR_INVAL;  // also rejects NaN
	if (!(pitch > 0.0f)) pitch = 1.0f;         // also rejects NaN
	if (pitch < 0.5f) pitch = 0.5f;
	if (pitch > 2.0f) pitch = 2.0f;
	if (vol > 1.0f) vol = 1.0f;

	const spd::hal::pc_audio::SamplePcm* sample =
	    spd::hal::pc_audio::sample_bank_find(g_sample_bank,
	                                        HAL_AUDIO_MAX_SAMPLES, id);
	if (!sample) {
#ifndef NDEBUG
		if (!g_sample_missing_warned[id]) {
			g_sample_missing_warned[id] = 1;
			fprintf(stderr,
			        "[spd audio] sample id %d has no PCM - run "
			        "tools/convert_audio.py (silence)\n",
			        (int)id);
		}
#endif
		return HAL_ERR_NOENT;
	}

	int slot = -1;
	int oldest_slot = 0;
	uint32_t oldest = 0xffffffffu;
	for (int i = 0; i < HAL_AUDIO_MAX_VOICES; ++i) {
		if (!g_voices[i].active) {
			slot = i;
			break;
		}
		if (g_voices[i].serial < oldest) {
			oldest = g_voices[i].serial;
			oldest_slot = i;
		}
	}
	if (slot < 0) slot = oldest_slot;  // out of voices: steal the oldest

	Voice& voice = g_voices[slot];
	voice.active = 1;
	voice.serial = ++g_voice_serial;
	voice.sample_id = id;
	voice.pos = 0.0;
	voice.step = spd::hal::pc_audio::sample_voice_step(sample->rate, pitch);
	voice.played = 0;
	voice.gain = vol;
	return slot;
}

void mix_voices(int32_t* acc, int frames) {
	const int kFadeFrames = 64;  // ~3 ms at 22050 Hz: de-click, not audible
	for (int vi = 0; vi < HAL_AUDIO_MAX_VOICES; ++vi) {
		Voice& voice = g_voices[vi];
		if (!voice.active) continue;
		// Re-lookup every chunk: a sample unloaded under a playing voice
		// ends the voice instead of dangling.
		const spd::hal::pc_audio::SamplePcm* sample =
		    spd::hal::pc_audio::sample_bank_find(
		        g_sample_bank, HAL_AUDIO_MAX_SAMPLES, voice.sample_id);
		if (!sample) {
			voice.active = 0;
			continue;
		}
		for (int f = 0; f < frames; ++f) {
			const uint32_t i0 = (uint32_t)voice.pos;
			if (i0 >= (uint32_t)sample->frames) {
				voice.active = 0;
				break;
			}
			const float frac = (float)(voice.pos - (double)i0);
			uint32_t i1 = i0 + 1;
			if (i1 >= (uint32_t)sample->frames) i1 = i0;  // one-shot: hold
			const float a = (float)sample->pcm[i0] / 32768.0f;
			const float b = (float)sample->pcm[i1] / 32768.0f;
			const float env = spd::hal::pc_audio::sample_voice_envelope(
			    voice.played, (double)sample->frames - voice.pos, kFadeFrames);
			acc[f] += (int32_t)((a + (b - a) * frac) * env * voice.gain *
			                    32767.0f);
			voice.pos += voice.step;
			++voice.played;
		}
	}
}

// Mix one chunk at unity gain, then apply the master volume and saturate.
// `frames` is at most kPumpChunkFrames.
void render_chunk(int16_t* out, int frames) {
	int32_t acc[kPumpChunkFrames];
	memset(acc, 0, (size_t)frames * sizeof(int32_t));
	// A paused sample pool keeps its voices (and their positions) but adds
	// nothing; music is a separate source and keeps playing.
	if (!g_samples_paused) mix_voices(acc, frames);
	g_music.mix_into(acc, frames, g_music_gain);
	for (int i = 0; i < frames; ++i) {
		out[i] = spd::hal::pc_audio::clamp16(
		    (int32_t)((float)acc[i] * g_audio_volume));
	}
}

void queue_chunk(const int16_t* pcm, int frames) {
	if (!g_audio_dev) return;
	const Uint32 bytes = (Uint32)((size_t)frames * sizeof(int16_t));
	if (SDL_GetQueuedAudioSize(g_audio_dev) + bytes > kMaxQueuedBytes) return;
	SDL_QueueAudio(g_audio_dev, pcm, bytes);
}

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
	g_scroll_x = 0.0f;
	g_scroll_y = 0.0f;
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

/* Debug readback for the replay harness: the last rendered frame as
 * 0xAARRGGBB, one row at a time from the top. SDL hands back ARGB8888, whose
 * 32-bit value is exactly 0xAARRGGBB on every endianness, but its rows are
 * padded to the surface pitch, so the copy below walks rows. Headless/dummy
 * runs have no renderer and read back directly from the software RGB565
 * framebuffer `g_fb` so replay capture works without opening a window. */
int hal_pc_capture_argb(std::uint32_t* out, int width, int height) {
	if (!out || width <= 0 || height <= 0) return HAL_ERR_INVAL;
	if (g_headless || !g_renderer) {
		if (!g_disp_init || !g_fb) return HAL_ERR_IO;
		memset(out, 0, (size_t)width * (size_t)height * sizeof(std::uint32_t));
		const int copyW = (width < g_disp_w) ? width : g_disp_w;
		const int copyH = (height < g_disp_h) ? height : g_disp_h;
		for (int y = 0; y < copyH; ++y) {
			const uint16_t* srcRow = g_fb + (size_t)y * (size_t)g_disp_w;
			std::uint32_t* dstRow = out + (size_t)y * (size_t)width;
			for (int x = 0; x < copyW; ++x) {
				const uint16_t p = srcRow[x];
				const std::uint32_t r5 = (p >> 11) & 0x1Fu;
				const std::uint32_t g6 = (p >> 5) & 0x3Fu;
				const std::uint32_t b5 = p & 0x1Fu;
				const std::uint32_t r8 = (r5 << 3) | (r5 >> 2);
				const std::uint32_t g8 = (g6 << 2) | (g6 >> 4);
				const std::uint32_t b8 = (b5 << 3) | (b5 >> 2);
				dstRow[x] = 0xFF000000u | (r8 << 16) | (g8 << 8) | b8;
			}
		}
		return HAL_OK;
	}

	int targetW = 0;
	int targetH = 0;
	if (SDL_GetRendererOutputSize(g_renderer, &targetW, &targetH) != 0 ||
	    targetW <= 0 || targetH <= 0) {
		SDL_ClearError();
		return HAL_ERR_IO;
	}

	SDL_Surface* shot = SDL_CreateRGBSurfaceWithFormat(
	    0, targetW, targetH, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!shot) return HAL_ERR_IO;
	if (!shot->pixels ||
	    SDL_RenderReadPixels(g_renderer, nullptr, SDL_PIXELFORMAT_ARGB8888,
	                         shot->pixels, shot->pitch) != 0) {
		SDL_FreeSurface(shot);
		return HAL_ERR_IO;
	}

	/* The caller asks for the logical frame, which may be smaller than the
	 * window (a resized or high-DPI desktop): copy the top-left crop and zero
	 * the rest so `out` always holds exactly width*height entries. */
	memset(out, 0, (size_t)width * (size_t)height * sizeof(std::uint32_t));
	const int copyW = (width < targetW) ? width : targetW;
	const int copyH = (height < targetH) ? height : targetH;
	for (int y = 0; y < copyH; ++y) {
		const uint8_t* row = (const uint8_t*)shot->pixels +
		                    (size_t)y * (size_t)shot->pitch;
		memcpy(out + (size_t)y * (size_t)width, row,
		       (size_t)copyW * sizeof(std::uint32_t));
	}
	SDL_FreeSurface(shot);
	return HAL_OK;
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

	/* Wheel deltas are one-shot too: report and clear. */
	out->scroll_x = g_scroll_x;
	out->scroll_y = g_scroll_y;
	g_scroll_x = 0.0f;
	g_scroll_y = 0.0f;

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

int hal_input_push_scroll(float x, float y) {
	g_scroll_x += x;
	g_scroll_y += y;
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
	std::lock_guard<std::mutex> guard(g_audio_lock);
	return start_voice(id, vol, pitch);
}

// Decode a staged sample once into the static bank. The bytes go through the
// HAL Files group (same path semantics as every other asset), then the pure
// decoders in audio_mix.h: OGG Vorbis (stb_vorbis), MP3 (dr_mp3) or RIFF/WAVE.
// The container is chosen by magic, never by extension, so an MP3 staged under
// any name is accepted. Re-loading an id replaces its PCM.
int hal_audio_load_sample(int32_t id, const char* path) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES || !path) return HAL_ERR_INVAL;
	const int32_t size = hal_files_size(path);
	if (size < 0) return (int)size;
	if (size == 0) return HAL_ERR_IO;
	uint8_t* bytes = (uint8_t*)malloc((size_t)size);
	if (!bytes) return HAL_ERR_NOMEM;
	const int32_t got = hal_files_read(path, bytes, size);
	if (got != size) {
		free(bytes);
		return HAL_ERR_IO;
	}
	spd::hal::pc_audio::SamplePcm decoded;
	const spd::hal::pc_audio::AudioContainer kind =
	    spd::hal::pc_audio::audio_container_of(bytes, (size_t)size);
	int rc;
	if (kind == spd::hal::pc_audio::AudioContainer::Ogg) {
		rc = spd::hal::pc_audio::decode_ogg_to_pcm(bytes, (size_t)size,
		                                          &decoded);
	} else if (kind == spd::hal::pc_audio::AudioContainer::Mp3) {
		rc = spd::hal::pc_audio::decode_mp3_to_pcm(bytes, (size_t)size,
		                                          &decoded);
	} else {
		rc = spd::hal::pc_audio::decode_wav_to_pcm(bytes, (size_t)size,
		                                          &decoded);
	}
	free(bytes);
	if (rc != HAL_OK) return rc;

	std::lock_guard<std::mutex> guard(g_audio_lock);
	spd::hal::pc_audio::sample_pcm_free(&g_sample_bank[id]);
	g_sample_bank[id] = decoded;
	g_sample_missing_warned[id] = 0;
	return HAL_OK;
}

// Music formats: the stream decodes the ORIGINAL OGG Vorbis with stb_vorbis
// (third_party/stb_vorbis), MP3 with dr_mp3 (third_party/dr_mp3), and
// RIFF/WAVE (PCM 8/16/24/32-bit or IEEE float32, mono/stereo, any rate); all
// are resampled to HAL_AUDIO_RATE. For a Java asset name ("music/caves_1.ogg")
// MusicStream::open() prefers the original under $SPD_ASSET_STAGE_DIR /
// "assets/generated" and only then retries the `.wav` staged by
// tools/convert_audio.py (sibling first, then $SPD_AUDIO_STAGE_DIR), so
// converted music still plays when the original is absent.
int hal_audio_music_stream_open(const char* path) {
	if (!path) return hal_audio_music_stop();
	std::lock_guard<std::mutex> guard(g_audio_lock);
	const int rc = g_music.open(path);
	// The setting is a HAL field because libGDX applies setLooping on the
	// player, not on the file: re-apply it to the freshly opened stream.
	g_music.set_looping(g_music_looping != 0);
	return rc;
}

int hal_audio_music_stop(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_music.close();
	return HAL_OK;
}

int hal_audio_music_set_looping(int looping) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_music_looping = looping ? 1 : 0;
	g_music.set_looping(g_music_looping != 0);
	return HAL_OK;
}

int hal_audio_music_completed(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	if (!g_music.completed()) return 0;
	// One-shot event (hal.h): a repeated poll must not replay the listener.
	g_music.clear_completed();
	return 1;
}

int hal_audio_music_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f;  // also clamps NaN
	if (vol > 1.0f) vol = 1.0f;
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_music_gain = vol;
	return HAL_OK;
}

float hal_audio_music_volume(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	return g_music_gain;
}

int hal_audio_pause_samples(int paused) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_samples_paused = paused ? 1 : 0;
	return HAL_OK;
}

int hal_audio_samples_paused(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	return g_samples_paused;
}

int hal_audio_unload_sample(int32_t id) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return HAL_ERR_INVAL;
	std::lock_guard<std::mutex> guard(g_audio_lock);
	if (!spd::hal::pc_audio::sample_bank_find(
	        g_sample_bank, HAL_AUDIO_MAX_SAMPLES, id)) {
		return HAL_ERR_NOENT;
	}
	// The voice mixer re-looks the bank up every chunk, so a playing voice
	// ends by itself instead of reading freed PCM.
	spd::hal::pc_audio::sample_pcm_free(&g_sample_bank[id]);
	g_sample_missing_warned[id] = 0;
	return HAL_OK;
}

int hal_audio_pump(int16_t* out, int frames) {
	if (!out || frames < 0) return HAL_ERR_INVAL;
	if (frames == 0) return 0;
	std::lock_guard<std::mutex> guard(g_audio_lock);
	if (!g_audio_enabled) {
		// Disabled = silent but still pumping (hal.h).
		memset(out, 0, (size_t)frames * sizeof(int16_t));
		return frames;
	}
	ensure_audio_device();

	int16_t chunk[kPumpChunkFrames];
	int done = 0;
	while (done < frames) {
		int n = frames - done;
		if (n > kPumpChunkFrames) n = kPumpChunkFrames;
		render_chunk(chunk, n);
		queue_chunk(chunk, n);
		memcpy(out + done, chunk, (size_t)n * sizeof(int16_t));
		done += n;
	}
	return frames;
}

void hal_audio_set_enabled(int enabled) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_audio_enabled = enabled ? 1 : 0;
	if (!g_audio_enabled) {
		stop_all_voices();
		if (g_audio_dev) SDL_ClearQueuedAudio(g_audio_dev);
	}
}

int hal_audio_enabled(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	return g_audio_enabled;
}

void hal_audio_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f; /* also clamps NaN */
	if (vol > 1.0f) vol = 1.0f;
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_audio_volume = vol;
}

float hal_audio_volume(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	return g_audio_volume;
}

// Idempotent: closes the device and stream, silences voices and leaves the
// master switch off (hal_init_all() turns it back on).
void hal_audio_shutdown(void) {
	std::lock_guard<std::mutex> guard(g_audio_lock);
	g_music.close();
	stop_all_voices();
	for (int i = 0; i < HAL_AUDIO_MAX_SAMPLES; ++i) {
		spd::hal::pc_audio::sample_pcm_free(&g_sample_bank[i]);
		g_sample_missing_warned[i] = 0;
	}
	g_voice_serial = 0;
	g_audio_enabled = 0;
	g_music_looping = 1;
	g_music_gain = 1.0f;
	g_samples_paused = 0;
	if (g_audio_dev) {
		SDL_CloseAudioDevice(g_audio_dev);
		g_audio_dev = 0;
	}
	g_audio_dev_tried = 0;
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
