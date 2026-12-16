// Pure, SDL-free helpers for the pc_sdl2 audio mixer.
//
// Split out of sdl_hal.cpp so the deterministic parts - tone synthesis, the
// int16 saturator and WAV decoding - can be exercised by a headless test that
// links the HAL stub instead of the SDL backend (tests link spd_hal_stub, not
// pc_sdl2; see tests/hal/test_pc_audio_mix.cpp). Nothing here touches SDL or
// any HAL audio state: sdl_hal.cpp owns the device, the voices and the stream.
//
// Everything is inline in one header on purpose: the test includes it with
// include root src/ ("hal/pc_sdl2/audio_mix.h") and needs no extra .cpp.
#ifndef SPD_HAL_PC_SDL2_AUDIO_MIX_H
#define SPD_HAL_PC_SDL2_AUDIO_MIX_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal/hal.h"

namespace spd {
namespace hal {
namespace pc_audio {

// ---- tone synthesis ----------------------------------------------------

// Triangle wave from a 32-bit phase accumulator, in [-16384, 16384).
// Chosen over a square wave because a one-shot sample is a "blip": a square
// edge is harsh, a triangle is soft and still cheap (no sine table, no math).
inline int32_t triangle_wave(uint32_t phase) {
	int32_t x = (int32_t)(phase >> 16);  // 0..65535
	if (x >= 32768) x = 65535 - x;       // fold the falling half: 0..32767
	return x - 16384;                    // centre it: -16384..16383
}

// 32-bit phase step for one HAL_AUDIO_RATE output frame. `pitch` follows the
// HAL contract (0.5..2.0, 1.0 nominal); anything non-positive or NaN is
// treated as 1.0 so a bad caller cannot stall or reverse a voice.
inline uint32_t phase_increment(uint32_t freq_hz, float pitch) {
	if (!(pitch > 0.0f)) pitch = 1.0f;
	double step = (double)freq_hz * (double)pitch * 4294967296.0 /
	              (double)HAL_AUDIO_RATE;
	if (step < 1.0) step = 1.0;
	if (step > 4294967295.0) step = 4294967295.0;
	return (uint32_t)step;
}

// Saturate a mixer accumulator to a signed 16-bit sample. Wraparound would
// turn a loud chord into noise, so the mixer always clamps.
inline int16_t clamp16(int32_t v) {
	if (v > 32767) return 32767;
	if (v < -32768) return -32768;
	return (int16_t)v;
}

// ---- WAV decoding ------------------------------------------------------

// Everything the WAV parser found in the RIFF header.
struct WavInfo {
	uint16_t format_tag;   // 1 = PCM, 3 = IEEE float
	uint16_t channels;     // 1 or 2
	uint32_t rate;         // source frames per second
	uint16_t bits;         // 8, 16, 24 or 32
	uint16_t block_align;  // bytes per source frame
	uint32_t data_offset;  // byte offset of the first sample
	uint32_t data_bytes;   // data chunk size as declared (caller clamps)
};

inline uint16_t read_le16(const uint8_t* p) {
	return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

inline uint32_t read_le32(const uint8_t* p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Parse a RIFF/WAVE prefix. `buf` holds the file from byte 0 and `len` is how
// many bytes are available; the data chunk only has to be *reached*, not
// contained, so an 8 KiB prefix is enough for any ordinary header.
// Returns 1 and fills *out on success, 0 otherwise.
//
// Supported: PCM 8/16/24/32-bit and 32-bit IEEE float, mono or stereo, any
// rate (the stream resamples). Unsupported on purpose: compressed WAV
// (ADPCM, A-law, mu-law), more than two channels, WAVE_FORMAT_EXTENSIBLE,
// RF64/WAVE64 - and every non-WAV container (OGG/MP3, which is what the Java
// game's music assets actually are).
inline int wav_parse_header(const uint8_t* buf, size_t len, WavInfo* out) {
	if (!buf || !out || len < 12) return 0;
	if (memcmp(buf, "RIFF", 4) != 0) return 0;
	if (memcmp(buf + 8, "WAVE", 4) != 0) return 0;

	WavInfo info;
	memset(&info, 0, sizeof(info));
	int have_fmt = 0;
	size_t pos = 12;
	while (pos + 8 <= len) {
		const uint8_t* id = buf + pos;
		const uint32_t size = read_le32(buf + pos + 4);
		const size_t body = pos + 8;
		if (memcmp(id, "fmt ", 4) == 0) {
			if (size < 16 || body + 16 > len) return 0;
			info.format_tag = read_le16(buf + body);
			info.channels = read_le16(buf + body + 2);
			info.rate = read_le32(buf + body + 4);
			info.block_align = read_le16(buf + body + 12);
			info.bits = read_le16(buf + body + 14);
			if (info.format_tag != 1 && info.format_tag != 3) return 0;
			if (info.channels < 1 || info.channels > 2) return 0;
			if (info.rate == 0) return 0;
			if (info.bits != 8 && info.bits != 16 && info.bits != 24 &&
			    info.bits != 32) {
				return 0;
			}
			if (info.format_tag == 3 && info.bits != 32) return 0;
			if (info.block_align == 0 || info.block_align > 8) return 0;
			// A frame must hold every sample of every channel; a smaller
			// stride would make the decoder read past the frame's bytes.
			if (info.block_align <
			    (uint16_t)(info.channels * ((info.bits + 7) / 8))) {
				return 0;
			}
			have_fmt = 1;
		} else if (memcmp(id, "data", 4) == 0) {
			if (!have_fmt) return 0;  // data before fmt: unusable
			info.data_offset = (uint32_t)body;
			info.data_bytes = size;
			*out = info;
			return 1;
		}
		if (size > len - body) break;  // cannot reach the next chunk header
		pos = body + size + (size & 1u);  // chunks are word-aligned
	}
	return 0;
}

// Decode one source sample to -1..1. `p` points at the first byte of the
// sample (not the frame): the caller advances by (bits + 7) / 8 per channel.
inline float wav_decode_sample(const uint8_t* p, uint16_t format_tag,
                               uint16_t bits) {
	if (!p) return 0.0f;
	if (format_tag == 3 && bits == 32) {
		const uint32_t raw = read_le32(p);
		float f = 0.0f;
		memcpy(&f, &raw, sizeof(f));
		if (!(f == f)) return 0.0f;  // NaN from a broken file
		if (f < -1.0f) f = -1.0f;
		if (f > 1.0f) f = 1.0f;
		return f;
	}
	if (format_tag != 1) return 0.0f;
	switch (bits) {
		case 8:   // unsigned, centred on 128
			return ((float)p[0] - 128.0f) / 128.0f;
		case 16:
			return (float)(int16_t)read_le16(p) / 32768.0f;
		case 24: {
			int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
			                      ((uint32_t)p[2] << 16));
			if (v & 0x800000) v |= (int32_t)0xFF000000u;  // sign-extend
			return (float)v / 8388608.0f;
		}
		case 32:
			return (float)(int32_t)read_le32(p) / 2147483648.0f;
		default:
			return 0.0f;
	}
}

// ---- one-shot sample bank ---------------------------------------------

// One decoded mono sample at its source rate. `pcm` is owned by whoever
// filled the struct in; SamplePcm itself never allocates or frees.
struct SamplePcm {
	int16_t* pcm;
	int32_t  frames;
	uint32_t rate;    // source frames per second (voices resample)
};

// Free the PCM and zero the struct. Safe on a zeroed or already-freed value.
inline void sample_pcm_free(SamplePcm* s) {
	if (!s) return;
	free(s->pcm);
	s->pcm = nullptr;
	s->frames = 0;
	s->rate = 0;
}

// Decode a whole RIFF/WAVE file held in memory to one mono int16 buffer at its
// source rate (stereo is averaged, every bit depth goes through
// wav_decode_sample). On HAL_OK *out owns a malloc'd buffer the caller frees
// with sample_pcm_free(). Refuses the same formats wav_parse_header refuses,
// plus zero-frame data. The declared data size is clamped to what `len`
// actually holds, so a truncated file decodes the frames it really has.
inline int decode_wav_to_pcm(const uint8_t* buf, size_t len, SamplePcm* out) {
	if (out) {
		out->pcm = nullptr;
		out->frames = 0;
		out->rate = 0;
	}
	if (!buf || !out) return HAL_ERR_INVAL;
	WavInfo info;
	if (!wav_parse_header(buf, len, &info)) return HAL_ERR_UNSUPPORTED;
	if ((size_t)info.data_offset > len) return HAL_ERR_IO;
	const size_t available = len - (size_t)info.data_offset;
	uint32_t data_bytes = info.data_bytes;
	if ((size_t)data_bytes > available) data_bytes = (uint32_t)available;
	const uint32_t frames = data_bytes / info.block_align;
	if (frames == 0) return HAL_ERR_UNSUPPORTED;
	// int32 frame count and int16 samples: keep the byte count in size_t range.
	if (frames > (uint32_t)0x3FFFFFFFu) return HAL_ERR_NOSPACE;

	int16_t* pcm = (int16_t*)malloc((size_t)frames * sizeof(int16_t));
	if (!pcm) return HAL_ERR_NOMEM;

	const size_t sample_bytes = (size_t)((info.bits + 7u) / 8u);
	const uint8_t* data = buf + info.data_offset;
	for (uint32_t i = 0; i < frames; ++i) {
		const uint8_t* frame = data + (size_t)i * (size_t)info.block_align;
		float sum = 0.0f;
		for (uint16_t c = 0; c < info.channels; ++c) {
			sum += wav_decode_sample(frame + (size_t)c * sample_bytes,
			                         info.format_tag, info.bits);
		}
		// *32768 (not 32767) is the exact inverse of wav_decode_sample's
		// /32768, so 16-bit input round-trips bit-exactly; clamp16 handles
		// the +1.0 end that then overflows int16.
		const float mono = sum / (float)info.channels;
		pcm[i] = clamp16((int32_t)(mono * 32768.0f));
	}

	out->pcm = pcm;
	out->frames = (int32_t)frames;
	out->rate = info.rate;
	return HAL_OK;
}

// Fixed-bank lookup by id. A slot is "missing" when it holds no PCM, zero
// frames or a zero rate; callers play silence for a missing id instead of
// falling back to a tone. Out-of-range ids are missing too.
inline const SamplePcm* sample_bank_find(const SamplePcm* bank, int count,
                                        int32_t id) {
	if (!bank || id < 0 || id >= count) return nullptr;
	const SamplePcm& slot = bank[id];
	if (!slot.pcm || slot.frames <= 0 || slot.rate == 0) return nullptr;
	return &slot;
}

// Source frames consumed per HAL output frame for a sample voice: the file's
// rate brought to HAL_AUDIO_RATE, scaled by the HAL pitch (0.5..2.0). Invalid
// pitch falls back to 1.0 so a bad caller cannot stall or reverse a voice.
inline double sample_voice_step(uint32_t source_rate, float pitch) {
	if (source_rate == 0) source_rate = HAL_AUDIO_RATE;
	if (!(pitch > 0.0f)) pitch = 1.0f;
	return (double)source_rate / (double)HAL_AUDIO_RATE * (double)pitch;
}

// Short linear fade at both ends of a one-shot so it never clicks: `played`
// output frames since the attack, `left` source frames until the end. The
// fade length is in output frames.
inline float sample_voice_envelope(int32_t played, double left,
                                   int32_t fade_frames) {
	if (fade_frames <= 0) return 1.0f;
	float env = 1.0f;
	if (played < fade_frames) env = (float)played / (float)fade_frames;
	if (left < (double)fade_frames) {
		const float tail = (float)left / (float)fade_frames;
		if (tail < env) env = tail;
	}
	if (env < 0.0f) env = 0.0f;
	if (env > 1.0f) env = 1.0f;
	return env;
}

// ---- staged audio names ------------------------------------------------

// Swap a trailing ".ogg"/".mp3" for ".wav" (the format tools/convert_audio.py
// stages). Returns false - leaving `out` untouched - when the name already
// ends in .wav or has an extension this port does not convert. Case matters:
// the Java asset names are lower case.
inline bool wav_name_for(const char* name, char* out, size_t cap) {
	if (!name || !out || cap == 0) return false;
	size_t len = strlen(name);
	if (len >= cap) return false;
	const char* ext = nullptr;
	if (len >= 4 && strcmp(name + len - 4, ".ogg") == 0) ext = ".ogg";
	else if (len >= 4 && strcmp(name + len - 4, ".mp3") == 0) ext = ".mp3";
	if (!ext) return false;
	memcpy(out, name, len - 4);
	memcpy(out + (len - 4), ".wav", 5);  // includes the NUL
	return true;
}

// "<root>/<name with .ogg/.mp3 swapped to .wav>". Empty root = the name alone.
// Returns false on overflow or an unconvertible name.
inline bool staged_wav_path(const char* name, const char* root, char* out,
                            size_t cap) {
	if (!out || cap == 0) return false;
	char wav[512];
	if (!wav_name_for(name, wav, sizeof(wav))) return false;
	const int n = snprintf(out, cap, "%s%s%s",
	                      (root && root[0]) ? root : "",
	                      (root && root[0]) ? "/" : "", wav);
	return n > 0 && (size_t)n < cap;
}

// Incremental WAV reader: decodes the file to one mono float stream at the
// source rate and linearly resamples it to HAL_AUDIO_RATE, looping at the end
// of the data chunk. The whole file is never loaded: a 512-frame cache is
// refilled on demand, so memory is bounded regardless of track length.
class WavStream {
public:
	WavStream()
	    : fp_(nullptr), info_(), total_frames_(0), pos_(0.0), ratio_(1.0),
	      cache_first_(0), cache_len_(0) {
		memset(cache_, 0, sizeof(cache_));
	}
	~WavStream() { close(); }

	WavStream(const WavStream&) = delete;
	WavStream& operator=(const WavStream&) = delete;

	// Open and parse a WAV file, replacing any current stream (a failed open
	// leaves none, mirroring the Java facade's reset-before-play). The path is
	// handed to stdio unchanged; when it does not open or is not WAV, a `.ogg`
	// /`.mp3` name is retried with the extension swapped to `.wav` (same
	// directory, then $SPD_AUDIO_STAGE_DIR) - the layout
	// tools/convert_audio.py stages. Blocking file I/O, exactly like
	// hal_audio_music_stream_open() is documented to be.
	int open(const char* path);
	void close();

	bool is_open() const { return fp_ != nullptr; }

	// Add `frames` mono samples (each source sample scaled by gain and
	// 32767) into acc[0..frames), looping the source as needed. Never
	// touches an audio device.
	void mix_into(int32_t* acc, int frames, float gain);

private:
	static constexpr uint32_t kCacheFrames = 512;

	int open_one(const char* path);
	void refill(uint32_t first);
	float sample_at(uint32_t idx);

	FILE*    fp_;
	WavInfo  info_;
	uint32_t total_frames_;
	double   pos_;    // fractional source frame position
	double   ratio_;  // source frames per HAL output frame
	float    cache_[512];
	uint32_t cache_first_;
	uint32_t cache_len_;
};

inline int WavStream::open_one(const char* path) {
	close();
	fp_ = fopen(path, "rb");
	if (!fp_) return HAL_ERR_IO;

	uint8_t hdr[8192];
	const size_t got = fread(hdr, 1, sizeof(hdr), fp_);
	if (!wav_parse_header(hdr, got, &info_)) {
		close();
		return HAL_ERR_UNSUPPORTED;
	}

	if (fseek(fp_, 0, SEEK_END) != 0) {
		close();
		return HAL_ERR_IO;
	}
	const long file_size = ftell(fp_);
	if (file_size < 0 || (long)info_.data_offset > file_size) {
		close();
		return HAL_ERR_IO;
	}
	uint32_t available =
	    (uint32_t)((long)file_size - (long)info_.data_offset);
	if (info_.data_bytes > available) info_.data_bytes = available;
	total_frames_ = info_.data_bytes / (uint32_t)info_.block_align;
	if (total_frames_ == 0) {
		close();
		return HAL_ERR_UNSUPPORTED;
	}
	pos_ = 0.0;
	ratio_ = (double)info_.rate / (double)HAL_AUDIO_RATE;
	cache_first_ = 0;
	cache_len_ = 0;
	return HAL_OK;
}

inline int WavStream::open(const char* path) {
	close();
	if (!path) return HAL_ERR_INVAL;
	const int first = open_one(path);
	if (first == HAL_OK) return HAL_OK;

	// The Java assets are OGG/MP3; tools/convert_audio.py stages WAV copies
	// with the same relative name. Try the sibling, then the staging dir
	// ($SPD_AUDIO_STAGE_DIR, default "assets/audio" - the same contract as
	// noosa/audio/audio_pump.h).
	char candidate[512];
	if (wav_name_for(path, candidate, sizeof(candidate))) {
		if (open_one(candidate) == HAL_OK) return HAL_OK;
	}
	const char* stage = getenv("SPD_AUDIO_STAGE_DIR");
	if (!stage || !stage[0]) stage = "assets/audio";
	if (staged_wav_path(path, stage, candidate, sizeof(candidate))) {
		if (open_one(candidate) == HAL_OK) return HAL_OK;
	}
	return first;
}

inline void WavStream::close() {
	if (fp_) {
		fclose(fp_);
		fp_ = nullptr;
	}
	memset(&info_, 0, sizeof(info_));
	total_frames_ = 0;
	pos_ = 0.0;
	ratio_ = 1.0;
	cache_first_ = 0;
	cache_len_ = 0;
}

// Decode source frames [first, first + kCacheFrames) into cache_.
inline void WavStream::refill(uint32_t first) {
	cache_first_ = first;
	cache_len_ = 0;
	if (!fp_ || first >= total_frames_) return;

	uint32_t want = total_frames_ - first;
	if (want > kCacheFrames) want = kCacheFrames;

	const long offset = (long)info_.data_offset +
	                    (long)first * (long)info_.block_align;
	if (fseek(fp_, offset, SEEK_SET) != 0) return;

	uint8_t raw[kCacheFrames * 8];
	const size_t bytes = (size_t)want * (size_t)info_.block_align;
	if (bytes > sizeof(raw)) return;
	const size_t got = fread(raw, 1, bytes, fp_);
	const uint32_t frames = (uint32_t)(got / (size_t)info_.block_align);
	const size_t sample_bytes = (size_t)((info_.bits + 7u) / 8u);
	for (uint32_t i = 0; i < frames; ++i) {
		const uint8_t* p = raw + (size_t)i * (size_t)info_.block_align;
		float sum = 0.0f;
		for (uint16_t c = 0; c < info_.channels; ++c) {
			sum += wav_decode_sample(p + (size_t)c * sample_bytes,
			                         info_.format_tag, info_.bits);
		}
		cache_[i] = sum / (float)info_.channels;  // downmix to mono
	}
	cache_len_ = frames;
}

inline float WavStream::sample_at(uint32_t idx) {
	if (idx >= total_frames_) return 0.0f;
	if (idx < cache_first_ || idx >= cache_first_ + cache_len_) refill(idx);
	if (idx < cache_first_ || idx >= cache_first_ + cache_len_) return 0.0f;
	return cache_[idx - cache_first_];
}

inline void WavStream::mix_into(int32_t* acc, int frames, float gain) {
	if (!acc || frames <= 0 || !fp_ || total_frames_ == 0) return;
	const double total = (double)total_frames_;
	for (int f = 0; f < frames; ++f) {
		const uint32_t i0 = (uint32_t)pos_;
		const float frac = (float)(pos_ - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= total_frames_) i1 = 0;  // loop point
		const float a = sample_at(i0);
		const float b = sample_at(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * gain * 32767.0f);
		pos_ += ratio_;
		while (pos_ >= total) pos_ -= total;
	}
}

}  // namespace pc_audio
}  // namespace hal
}  // namespace spd

#endif  // SPD_HAL_PC_SDL2_AUDIO_MIX_H
