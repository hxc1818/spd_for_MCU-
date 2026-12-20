/* rp2350 HAL backend - the Audio group.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * hal.h group 4: one-shot voices, a music stream (looping or one-shot) and
 * the mono pull pump. The mixer is real and independent of the hardware, so hal_audio_pump
 * always produces PCM; every rendered chunk is also handed to the I2S sink in
 * pico_i2s.cpp, which is a no-op until the board pin map assigns the I2S pins
 * (src/hal/rp2350/board_pins.h). Music is RIFF/WAVE through the HAL Files group.
 *
 * PICO-19 decode decision (measured 2026-12-17): WAV staging stays the default.
 * The Java game ships OGG music and MP3 sounds and the PC HAL decodes both
 * (stb_vorbis / dr_mp3), but on the RP2350:
 *  - SRAM budget: 520 KiB total - 300 KiB framebuffer (480x320 RGB565) - 52 KiB
 *    backend statics (32 KiB sample arena, 4 KiB I2S ring, 2 KiB mixer
 *    accumulator, 2.5 KiB WAV/cache scratch, ~11.5 KiB RAM FS tables) - 2 KiB
 *    stack = ~166 KiB left for the SDK runtime, the engine's statics and the
 *    game heap.
 *  - OGG: stb_vorbis v1.22 needs setup_memory_required = 176296 B plus ~4 KiB
 *    setup temp, the per-frame temp and output buffers (see
 *    third_party/stb_vorbis/README.md): > 180 KiB, more than the ~166 KiB
 *    above, so OGG stays refused.
 *  - MP3: dr_mp3 v0.7.3 sizeof(drmp3) = 32376 B on x86-64 and 32280 B on
 *    Cortex-M33 (16236 B of that is decoder scratch, 9216 B the PCM frame
 *    cache), plus dr_mp3's 65536 B stream cache = 95.5 KiB (47.5 KiB with a
 *    16 KiB cache). It fits beside the framebuffer but would eat most of what
 *    is left for the game heap.
 *  - PSRAM: the 8 MiB PSRAM could hold either decoder once an allocator
 *    exists. Design cost: a 16 B block header + up to 7 B alignment padding
 *    per block (<= 48 B for drmp3's two buffers); PSRAM access latency goes
 *    through the XIP cache and is hardware-only (PICO-18). No PSRAM driver,
 *    allocator or pin map exists yet (PICO-15 is blocked).
 *  - No I2S DAC is wired yet either, so decoded PCM could only reach the ring.
 * Revisit when the PSRAM pins are assigned, an allocator lands, pico CI
 * reports the firmware's real memory usage and an I2S DAC is wired; MP3 via a
 * PSRAM-backed dr_mp3 is then the first candidate. Until then OGG and MP3 stay
 * unsupported:
 * hal_audio_music_stream_open() retries the `.wav` staged by
 * tools/convert_audio.py and only reports HAL_ERR_UNSUPPORTED when neither
 * exists. One-shot SFX play from the bounded sample bank (hal_audio_load_-
 * sample, RIFF/WAVE only); a missing id is silence, never a synthesized tone.
 *
 * No mutex: the RP2350 build has no threads and no audio callback - the game
 * calls hal_audio_pump from its own loop.
 */
#include "hal/rp2350/pico_hal.h"
#include "hal/rp2350/pico_i2s.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

/* ------------------------------------------------------------- voices --- */

/* One-shot voice over the sample bank: `pos` is a fractional source frame,
 * `step` source frames per HAL output frame (file rate + pitch). */
struct Voice {
	int active;
	uint32_t serial;
	int32_t sampleId;
	double pos;
	double step;
	int32_t played;
	float gain;
};

Voice g_voices[HAL_AUDIO_MAX_VOICES];
uint32_t g_voice_serial = 0;
int g_enabled = 1;
float g_volume = 1.0f;

/* ---------------------------------------------------------- sample bank --- */

struct SampleEntry {
	const int16_t* pcm;
	int32_t frames;
	uint32_t rate;
};

SampleEntry g_samples[HAL_AUDIO_MAX_SAMPLES];
uint8_t g_sampleWarned[HAL_AUDIO_MAX_SAMPLES];

/* Bounded PCM arena: 520 KB of RAM cannot hold the whole Java sound set, so
 * hal_audio_load_sample() refuses with HAL_ERR_NOMEM once this is full
 * instead of overcommitting. 16K mono frames = 32 KB, ~0.75 s of audio.
 * Entries are never reclaimed: ids are loaded once at boot, and reloading or
 * unloading an id (hal_audio_unload_sample) only clears the id, it does not
 * return its frames to the arena - a bump allocator has no block headers to
 * find the allocation again, and the arena is reused in full on reboot. */
int16_t g_sampleArena[16384];
int32_t g_sampleArenaUsed = 0;

const SampleEntry* find_sample(int32_t id) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return nullptr;
	const SampleEntry& entry = g_samples[id];
	if (entry.pcm == nullptr || entry.frames <= 0 || entry.rate == 0) {
		return nullptr;
	}
	return &entry;
}

int16_t clamp16(int32_t value) {
	if (value > 32767) return 32767;
	if (value < -32768) return -32768;
	return (int16_t)value;
}

/* -------------------------------------------------------------- music --- */

uint16_t read_le16(const uint8_t* p) {
	return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

uint32_t read_le32(const uint8_t* p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

struct WavInfo {
	uint16_t format = 0;
	uint16_t channels = 0;
	uint16_t bits = 0;
	uint16_t blockAlign = 0;
	uint32_t rate = 0;
	uint32_t dataOffset = 0;
	uint32_t dataBytes = 0;
};

/* 128 source frames per cache refill: 1 KB of raw bytes, small enough for the
 * RP2350's stack budget. Static, because the mixer is single-threaded. */
const uint32_t kCacheFrames = 128;

HalFile* g_music_file = nullptr;
WavInfo g_music;
uint32_t g_musicFrames = 0;
double g_musicPos = 0.0;
double g_musicRatio = 1.0;
float g_musicCache[kCacheFrames];
uint32_t g_cacheFirst = 0;
uint32_t g_cacheLen = 0;
/* hal.h music state: looping (default, like libGDX), the one-shot completion
 * event and the per-source gain the fade envelope drives. They survive
 * open/stop like MusicStream's fields on the PC backend. */
bool g_musicLooping = true;
bool g_musicCompleted = false;
float g_musicGain = 1.0f;
/* hal_audio_pause_samples(): freeze one-shot voices, never music. */
int g_samplesPaused = 0;

bool parse_wav(HalFile* file, WavInfo& info) {
	uint8_t riff[12];
	if (hal_files_seek(file, 0, 0) != 0) return false;
	if (hal_files_read_at(file, riff, (int32_t)sizeof(riff)) !=
	    (int32_t)sizeof(riff)) {
		return false;
	}
	if (std::memcmp(riff, "RIFF", 4) != 0 ||
	    std::memcmp(riff + 8, "WAVE", 4) != 0) {
		return false;
	}

	bool haveFormat = false;
	int64_t pos = 12;
	for (int guard = 0; guard < 64; ++guard) {
		uint8_t chunk[8];
		if (hal_files_seek(file, pos, 0) != pos) return false;
		if (hal_files_read_at(file, chunk, 8) != 8) return false;
		const uint32_t size = read_le32(chunk + 4);

		if (std::memcmp(chunk, "fmt ", 4) == 0) {
			uint8_t fmt[16];
			if (size < 16 || hal_files_read_at(file, fmt, 16) != 16) {
				return false;
			}
			info.format = read_le16(fmt);
			info.channels = read_le16(fmt + 2);
			info.rate = read_le32(fmt + 4);
			info.blockAlign = read_le16(fmt + 12);
			info.bits = read_le16(fmt + 14);
			if (info.format != 1) return false;  /* PCM only */
			if (info.channels < 1 || info.channels > 2) return false;
			if (info.rate == 0 || info.blockAlign == 0) return false;
			if (info.bits != 8 && info.bits != 16 && info.bits != 24 &&
			    info.bits != 32) {
				return false;
			}
			haveFormat = true;
		} else if (std::memcmp(chunk, "data", 4) == 0) {
			if (!haveFormat) return false;
			info.dataOffset = (uint32_t)(pos + 8);
			info.dataBytes = size;
			return true;
		}
		pos += 8 + (int64_t)size + (int64_t)(size & 1u);
	}
	return false;
}

void close_music(void) {
	if (g_music_file != nullptr) {
		hal_files_close(g_music_file);
		g_music_file = nullptr;
	}
	g_music = WavInfo();
	g_musicFrames = 0;
	g_musicPos = 0.0;
	g_musicRatio = 1.0;
	g_cacheFirst = 0;
	g_cacheLen = 0;
	g_musicCompleted = false;  /* looping/gain persist across opens */
}

float decode_pcm(const uint8_t* p, uint16_t format, uint16_t bits) {
	if (format != 1) return 0.0f;  /* PCM only (parse_wav rejects the rest) */
	switch (bits) {
	case 8:
		return ((float)p[0] - 128.0f) / 128.0f;
	case 16:
		return (float)(int16_t)read_le16(p) / 32768.0f;
	case 24: {
		int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
		                      ((uint32_t)p[2] << 16));
		if (v & 0x800000) v |= (int32_t)0xFF000000u;
		return (float)v / 8388608.0f;
	}
	case 32:
		return (float)(int32_t)read_le32(p) / 2147483648.0f;
	default:
		return 0.0f;
	}
}

float decode_sample(const uint8_t* p) {
	return decode_pcm(p, g_music.format, g_music.bits);
}

void refill_cache(uint32_t first) {
	g_cacheFirst = first;
	g_cacheLen = 0;
	if (g_music_file == nullptr || first >= g_musicFrames) return;

	uint32_t want = g_musicFrames - first;
	if (want > kCacheFrames) want = kCacheFrames;
	const int64_t offset = (int64_t)g_music.dataOffset +
	                       (int64_t)first * (int64_t)g_music.blockAlign;
	if (hal_files_seek(g_music_file, offset, 0) != offset) return;

	static uint8_t raw[kCacheFrames * 8];
	const int32_t bytes = (int32_t)(want * g_music.blockAlign);
	if (bytes > (int32_t)sizeof(raw)) return;
	const int32_t got = hal_files_read_at(g_music_file, raw, bytes);
	const uint32_t frames = (uint32_t)got / g_music.blockAlign;
	const uint32_t sampleBytes = (g_music.bits + 7u) / 8u;
	for (uint32_t i = 0; i < frames; ++i) {
		const uint8_t* frame = raw + (size_t)i * g_music.blockAlign;
		float sum = 0.0f;
		for (uint16_t c = 0; c < g_music.channels; ++c) {
			sum += decode_sample(frame + (size_t)c * sampleBytes);
		}
		g_musicCache[i] = sum / (float)g_music.channels;
	}
	g_cacheLen = frames;
}

float music_sample(uint32_t index) {
	if (index >= g_musicFrames) return 0.0f;
	if (index < g_cacheFirst || index >= g_cacheFirst + g_cacheLen) {
		refill_cache(index);
	}
	if (index < g_cacheFirst || index >= g_cacheFirst + g_cacheLen) {
		return 0.0f;
	}
	return g_musicCache[index - g_cacheFirst];
}

void mix_music(int32_t* acc, int frames) {
	if (g_music_file == nullptr || g_musicFrames == 0) return;
	if (g_musicCompleted) return;  /* non-looping stream already ended */
	const double total = (double)g_musicFrames;
	for (int f = 0; f < frames; ++f) {
		const uint32_t i0 = (uint32_t)g_musicPos;
		const float frac = (float)(g_musicPos - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= g_musicFrames) i1 = g_musicLooping ? 0 : i0;  /* loop point */
		const float a = music_sample(i0);
		const float b = music_sample(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * g_musicGain * 32767.0f);
		g_musicPos += g_musicRatio;
		if (g_musicPos >= total) {
			if (g_musicLooping) {
				while (g_musicPos >= total) g_musicPos -= total;
			} else {
				g_musicPos = total;
				g_musicCompleted = true;
				break;
			}
		}
	}
}

/* ------------------------------------------------------- sample loading --- */

/* Decode one staged WAV into the bounded arena (see g_sampleArena). */
int load_sample(int32_t id, const char* path) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES || path == nullptr) {
		return HAL_ERR_INVAL;
	}
	HalFile* file = hal_files_open(path, "rb");
	if (file == nullptr) return HAL_ERR_NOENT;

	WavInfo info;
	if (!parse_wav(file, info)) {
		hal_files_close(file);
		return HAL_ERR_UNSUPPORTED;
	}
	const int64_t fileSize = hal_files_seek(file, 0, 2);
	if (fileSize < 0 || (int64_t)info.dataOffset > fileSize) {
		hal_files_close(file);
		return HAL_ERR_IO;
	}
	uint32_t available = (uint32_t)(fileSize - (int64_t)info.dataOffset);
	if (info.dataBytes > available) info.dataBytes = available;
	const uint32_t frames = info.dataBytes / info.blockAlign;
	if (frames == 0) {
		hal_files_close(file);
		return HAL_ERR_UNSUPPORTED;
	}
	const int32_t arenaFrames =
	    (int32_t)(sizeof(g_sampleArena) / sizeof(g_sampleArena[0]));
	if (frames > (uint32_t)arenaFrames ||
	    g_sampleArenaUsed + (int32_t)frames > arenaFrames) {
		hal_files_close(file);
		return HAL_ERR_NOMEM;
	}
	const int64_t offset = (int64_t)info.dataOffset;
	if (hal_files_seek(file, offset, 0) != offset) {
		hal_files_close(file);
		return HAL_ERR_IO;
	}

	int16_t* dst = g_sampleArena + g_sampleArenaUsed;
	const uint32_t sampleBytes = (info.bits + 7u) / 8u;
	static uint8_t raw[128 * 8];  /* static: MCU stack budget */
	uint32_t done = 0;
	while (done < frames) {
		uint32_t want = frames - done;
		if (want > 128) want = 128;
		const int32_t bytes = (int32_t)(want * info.blockAlign);
		const int32_t got = hal_files_read_at(file, raw, bytes);
		if (got <= 0) break;
		const uint32_t n = (uint32_t)got / info.blockAlign;
		if (n == 0) break;
		for (uint32_t i = 0; i < n; ++i) {
			const uint8_t* frame = raw + (size_t)i * info.blockAlign;
			float sum = 0.0f;
			for (uint16_t c = 0; c < info.channels; ++c) {
				sum += decode_pcm(frame + (size_t)c * sampleBytes,
				                  info.format, info.bits);
			}
			dst[done + i] =
			    clamp16((int32_t)(sum / (float)info.channels * 32768.0f));
		}
		done += n;
	}
	hal_files_close(file);
	if (done != frames) return HAL_ERR_IO;

	g_samples[id].pcm = dst;
	g_samples[id].frames = (int32_t)frames;
	g_samples[id].rate = info.rate;
	g_sampleArenaUsed += (int32_t)frames;
	return HAL_OK;
}

/* -------------------------------------------------------------- mixing --- */

const int kChunkFrames = 512;

void mix_voices(int32_t* acc, int frames) {
	const int32_t kFadeFrames = 64;  /* ~3 ms at 22050 Hz: de-click only */
	for (int v = 0; v < HAL_AUDIO_MAX_VOICES; ++v) {
		Voice& voice = g_voices[v];
		if (!voice.active) continue;
		const SampleEntry* sample = find_sample(voice.sampleId);
		if (sample == nullptr) {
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
			if (i1 >= (uint32_t)sample->frames) i1 = i0;  /* one-shot: hold */
			const float a = (float)sample->pcm[i0] / 32768.0f;
			const float b = (float)sample->pcm[i1] / 32768.0f;
			float env = 1.0f;
			if (voice.played < kFadeFrames) {
				env = (float)voice.played / (float)kFadeFrames;
			}
			const double left = (double)sample->frames - voice.pos;
			if (left < (double)kFadeFrames) {
				const float tail = (float)left / (float)kFadeFrames;
				if (tail < env) env = tail;
			}
			acc[f] += (int32_t)((a + (b - a) * frac) * env * voice.gain *
			                    32767.0f);
			voice.pos += voice.step;
			++voice.played;
		}
	}
}

void render_chunk(int16_t* out, int frames) {
	/* Static scratch: 2 KB is too much for the MCU stack, and the mixer is
	 * not reentrant (one game loop, no audio callback). */
	static int32_t acc[kChunkFrames];
	std::memset(acc, 0, (size_t)frames * sizeof(int32_t));
	/* Paused samples keep their voices and positions but add nothing. */
	if (!g_samplesPaused) mix_voices(acc, frames);
	mix_music(acc, frames);
	for (int i = 0; i < frames; ++i) {
		out[i] = clamp16((int32_t)((float)acc[i] * g_volume));
	}
}

}  /* namespace */

/* ======================================================================
 * hal.h Audio group
 * ====================================================================== */

extern "C" int hal_audio_load_sample(int32_t id, const char* path) {
	return load_sample(id, path);
}

extern "C" int32_t hal_audio_play_sample(int32_t id, float vol, float pitch) {
	if (!g_enabled || !(g_volume > 0.0f)) return HAL_ERR_UNSUPPORTED;
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return HAL_ERR_INVAL;
	if (!(vol > 0.0f)) return HAL_ERR_INVAL;
	if (!(pitch > 0.0f)) pitch = 1.0f;
	if (pitch < 0.5f) pitch = 0.5f;
	if (pitch > 2.0f) pitch = 2.0f;
	if (vol > 1.0f) vol = 1.0f;

	const SampleEntry* sample = find_sample(id);
	if (sample == nullptr) {
		/* Missing id = silence. Never a synthesized fallback tone. */
#ifndef NDEBUG
		if (!g_sampleWarned[id]) {
			g_sampleWarned[id] = 1;
			std::fprintf(stderr,
			             "[pico audio] sample id %d has no PCM (silence)\n",
			             (int)id);
		}
#endif
		return HAL_ERR_NOENT;
	}

	int slot = -1;
	int oldestSlot = 0;
	uint32_t oldest = 0xFFFFFFFFu;
	for (int i = 0; i < HAL_AUDIO_MAX_VOICES; ++i) {
		if (!g_voices[i].active) {
			slot = i;
			break;
		}
		if (g_voices[i].serial < oldest) {
			oldest = g_voices[i].serial;
			oldestSlot = i;
		}
	}
	if (slot < 0) slot = oldestSlot;

	Voice& voice = g_voices[slot];
	voice.active = 1;
	voice.serial = ++g_voice_serial;
	voice.sampleId = id;
	voice.pos = 0.0;
	voice.step = (double)sample->rate / (double)HAL_AUDIO_RATE * (double)pitch;
	voice.played = 0;
	voice.gain = vol;
	return slot;
}

/* ".ogg"/".mp3" -> the ".wav" sibling staged by tools/convert_audio.py.
 * False when the name is already WAV or unknown. */
bool wav_sibling(const char* path, char* out, size_t cap) {
	if (path == nullptr) return false;
	const size_t len = std::strlen(path);
	if (len < 4 || len >= cap) return false;
	const char* tail = path + len - 4;
	if (std::strcmp(tail, ".ogg") != 0 && std::strcmp(tail, ".mp3") != 0) {
		return false;
	}
	std::memcpy(out, path, len - 4);
	std::memcpy(out + (len - 4), ".wav", 5);  /* includes the NUL */
	return true;
}

int open_music(const char* path) {
	close_music();
	g_music_file = hal_files_open(path, "rb");
	if (g_music_file == nullptr) return HAL_ERR_IO;
	if (!parse_wav(g_music_file, g_music)) {
		close_music();
		/* OGG is refused on purpose (memory - see the file comment); the
		 * caller then retries the converted WAV. */
		return HAL_ERR_UNSUPPORTED;
	}

	const int64_t fileSize = hal_files_seek(g_music_file, 0, 2);
	if (fileSize < 0 || (int64_t)g_music.dataOffset > fileSize) {
		close_music();
		return HAL_ERR_IO;
	}
	uint32_t available = (uint32_t)(fileSize - (int64_t)g_music.dataOffset);
	if (g_music.dataBytes > available) g_music.dataBytes = available;
	g_musicFrames = g_music.dataBytes / g_music.blockAlign;
	if (g_musicFrames == 0) {
		close_music();
		return HAL_ERR_UNSUPPORTED;
	}
	g_musicRatio = (double)g_music.rate / (double)HAL_AUDIO_RATE;
	g_musicPos = 0.0;
	g_cacheFirst = 0;
	g_cacheLen = 0;
	return HAL_OK;
}

extern "C" int hal_audio_music_stream_open(const char* path) {
	if (path == nullptr) return hal_audio_music_stop();
	int rc = open_music(path);
	char candidate[512];
	if (rc != HAL_OK && wav_sibling(path, candidate, sizeof(candidate))) {
		rc = open_music(candidate);  /* converted track, if staged */
	}
	return rc;
}

extern "C" int hal_audio_music_stop(void) {
	close_music();
	return HAL_OK;
}

extern "C" int hal_audio_music_set_looping(int looping) {
	g_musicLooping = looping != 0;
	return HAL_OK;
}

extern "C" int hal_audio_music_completed(void) {
	if (!g_musicCompleted) return 0;
	g_musicCompleted = false;  /* one-shot event (hal.h) */
	return g_musicLooping ? 0 : 1;  /* a looping stream wrapped instead */
}

extern "C" int hal_audio_music_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f;  /* also clamps NaN */
	if (vol > 1.0f) vol = 1.0f;
	g_musicGain = vol;
	return HAL_OK;
}

extern "C" float hal_audio_music_volume(void) { return g_musicGain; }

extern "C" int hal_audio_pause_samples(int paused) {
	g_samplesPaused = paused ? 1 : 0;
	return HAL_OK;
}

extern "C" int hal_audio_samples_paused(void) { return g_samplesPaused; }

extern "C" int hal_audio_unload_sample(int32_t id) {
	if (id < 0 || id >= HAL_AUDIO_MAX_SAMPLES) return HAL_ERR_INVAL;
	if (g_samples[id].pcm == nullptr) return HAL_ERR_NOENT;
	/* The arena is a bump allocator: the frames stay reserved (see the
	 * g_sampleArena note), but the id is silent and its voice ends on the
	 * next mix. */
	g_samples[id].pcm = nullptr;
	g_samples[id].frames = 0;
	g_samples[id].rate = 0;
	return HAL_OK;
}

extern "C" int hal_audio_pump(int16_t* out, int frames) {
	if (out == nullptr || frames < 0) return HAL_ERR_INVAL;
	if (frames == 0) return 0;
	if (!g_enabled) {
		std::memset(out, 0, (size_t)frames * sizeof(int16_t));
		/* Keep the hardware sink fed with silence: the DMA never stops, and
		 * an unfed ring would replay its last contents. */
		spd::pico::i2s_write_mono(out, frames);
		return frames;
	}
	int done = 0;
	while (done < frames) {
		int n = frames - done;
		if (n > kChunkFrames) n = kChunkFrames;
		render_chunk(out + done, n);
		/* Hardware sink: a documented no-op while the I2S pins are
		 * unassigned, and never blocking when they are (it drops instead). */
		spd::pico::i2s_write_mono(out + done, n);
		done += n;
	}
	return frames;
}

extern "C" void hal_audio_set_enabled(int enabled) {
	g_enabled = enabled ? 1 : 0;
	if (!g_enabled) {
		std::memset(g_voices, 0, sizeof(g_voices));
	}
}

extern "C" int hal_audio_enabled(void) { return g_enabled; }

extern "C" void hal_audio_set_volume(float vol) {
	if (!(vol >= 0.0f)) vol = 0.0f;
	if (vol > 1.0f) vol = 1.0f;
	g_volume = vol;
}

extern "C" float hal_audio_volume(void) { return g_volume; }

extern "C" void hal_audio_shutdown(void) {
	close_music();
	spd::pico::i2s_shutdown();  /* stop DMA/PIO and release the hardware */
	std::memset(g_voices, 0, sizeof(g_voices));
	std::memset(g_samples, 0, sizeof(g_samples));
	std::memset(g_sampleWarned, 0, sizeof(g_sampleWarned));
	g_sampleArenaUsed = 0;
	g_voice_serial = 0;
	g_musicLooping = true;
	g_musicCompleted = false;
	g_musicGain = 1.0f;
	g_samplesPaused = 0;
	g_enabled = 0;
}
