/* rp2350 HAL backend - the Audio group.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * hal.h group 4: one-shot voices, a looping music stream and the mono pull
 * pump. The mixer is real and independent of the hardware, so hal_audio_pump
 * always produces PCM; driving an I2S/PWM DAC is a separate seam and the board
 * pins for it are unassigned today (boards/spd_rp2350.h), so nothing is written
 * to a peripheral yet. Music is RIFF/WAVE through the HAL Files group, which is
 * the only format the port can decode without a codec - the Java game ships
 * OGG, so hal_audio_music_stream_open() honestly returns HAL_ERR_UNSUPPORTED
 * for those files instead of pretending to play them.
 *
 * No mutex: the RP2350 build has no threads and no audio callback - the game
 * calls hal_audio_pump from its own loop.
 */
#include "hal/rp2350/pico_hal.h"

#include <cstdint>
#include <cstring>

namespace {

/* ------------------------------------------------------------- voices --- */

const int kToneCount = 16;
const uint16_t kToneHz[kToneCount] = {
	220, 247, 262, 294, 330, 349, 392, 440,
	494, 523, 587, 659, 698, 784, 880, 988
};

struct Voice {
	int active;
	uint32_t serial;
	uint32_t phase;
	uint32_t step;
	int32_t remaining;
	int32_t length;
	float gain;
};

Voice g_voices[HAL_AUDIO_MAX_VOICES];
uint32_t g_voice_serial = 0;
int g_enabled = 1;
float g_volume = 1.0f;

/* Same triangle wave as the desktop mixer (hal/pc_sdl2/audio_mix.h). */
int32_t triangle_wave(uint32_t phase) {
	int32_t x = (int32_t)(phase >> 16);
	if (x >= 32768) x = 65535 - x;
	return x - 16384;
}

uint32_t phase_increment(uint32_t freq, float pitch) {
	if (!(pitch > 0.0f)) pitch = 1.0f;
	double step = (double)freq * (double)pitch * 4294967296.0 /
	              (double)HAL_AUDIO_RATE;
	if (step < 1.0) step = 1.0;
	if (step > 4294967295.0) step = 4294967295.0;
	return (uint32_t)step;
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
}

float decode_sample(const uint8_t* p) {
	if (g_music.format != 1) return 0.0f;
	switch (g_music.bits) {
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
	const double total = (double)g_musicFrames;
	for (int f = 0; f < frames; ++f) {
		const uint32_t i0 = (uint32_t)g_musicPos;
		const float frac = (float)(g_musicPos - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= g_musicFrames) i1 = 0;  /* loop point */
		const float a = music_sample(i0);
		const float b = music_sample(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * 32767.0f);
		g_musicPos += g_musicRatio;
		while (g_musicPos >= total) g_musicPos -= total;
	}
}

/* -------------------------------------------------------------- mixing --- */

const int kChunkFrames = 512;

void mix_voices(int32_t* acc, int frames) {
	for (int v = 0; v < HAL_AUDIO_MAX_VOICES; ++v) {
		Voice& voice = g_voices[v];
		if (!voice.active) continue;
		for (int f = 0; f < frames; ++f) {
			const float envelope =
			    (float)voice.remaining / (float)voice.length;
			acc[f] += (int32_t)((float)triangle_wave(voice.phase) *
			                    voice.gain * envelope);
			voice.phase += voice.step;
			if (--voice.remaining <= 0) {
				voice.active = 0;
				break;
			}
		}
	}
}

void render_chunk(int16_t* out, int frames) {
	/* Static scratch: 2 KB is too much for the MCU stack, and the mixer is
	 * not reentrant (one game loop, no audio callback). */
	static int32_t acc[kChunkFrames];
	std::memset(acc, 0, (size_t)frames * sizeof(int32_t));
	mix_voices(acc, frames);
	mix_music(acc, frames);
	for (int i = 0; i < frames; ++i) {
		out[i] = clamp16((int32_t)((float)acc[i] * g_volume));
	}
}

}  /* namespace */

/* ======================================================================
 * hal.h Audio group
 * ====================================================================== */

extern "C" int32_t hal_audio_play_sample(int32_t id, float vol, float pitch) {
	if (!g_enabled || !(g_volume > 0.0f)) return HAL_ERR_UNSUPPORTED;
	if (id < 0) return HAL_ERR_INVAL;
	if (!(vol > 0.0f)) return HAL_ERR_INVAL;
	if (!(pitch > 0.0f)) pitch = 1.0f;
	if (pitch < 0.5f) pitch = 0.5f;
	if (pitch > 2.0f) pitch = 2.0f;
	if (vol > 1.0f) vol = 1.0f;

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
	voice.phase = 0x40000000u;
	voice.step = phase_increment(kToneHz[id % kToneCount], pitch);
	int32_t length = (int32_t)(0.22f * (float)HAL_AUDIO_RATE / pitch);
	if (length < 256) length = 256;
	if (length > HAL_AUDIO_RATE) length = HAL_AUDIO_RATE;
	voice.length = length;
	voice.remaining = length;
	voice.gain = vol;
	return slot;
}

extern "C" int hal_audio_music_stream_open(const char* path) {
	if (path == nullptr) return hal_audio_music_stop();
	close_music();
	g_music_file = hal_files_open(path, "rb");
	if (g_music_file == nullptr) return HAL_ERR_IO;
	if (!parse_wav(g_music_file, g_music)) {
		close_music();
		return HAL_ERR_UNSUPPORTED;  /* OGG/MP3 need a codec */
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

extern "C" int hal_audio_music_stop(void) {
	close_music();
	return HAL_OK;
}

extern "C" int hal_audio_pump(int16_t* out, int frames) {
	if (out == nullptr || frames < 0) return HAL_ERR_INVAL;
	if (frames == 0) return 0;
	if (!g_enabled) {
		std::memset(out, 0, (size_t)frames * sizeof(int16_t));
		return frames;
	}
	int done = 0;
	while (done < frames) {
		int n = frames - done;
		if (n > kChunkFrames) n = kChunkFrames;
		render_chunk(out + done, n);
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
	std::memset(g_voices, 0, sizeof(g_voices));
	g_voice_serial = 0;
	g_enabled = 0;
}
