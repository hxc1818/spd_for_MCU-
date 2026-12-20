// Pure, SDL-free helpers for the pc_sdl2 audio mixer.
//
// Split out of sdl_hal.cpp so the deterministic parts - tone synthesis, the
// int16 saturator, WAV, OGG Vorbis and MP3 decoding - can be exercised by a
// headless test that links the HAL stub instead of the SDL backend (tests link
// spd_hal_stub, not pc_sdl2; see tests/hal/test_pc_audio_mix.cpp,
// tests/hal/test_wave41_ogg.cpp and tests/hal/test_wave42_mp3.cpp). Nothing
// here touches SDL or any HAL audio state: sdl_hal.cpp owns the device, the
// voices and the stream.
//
// Everything is inline in one header on purpose: the test includes it with
// include root src/ ("hal/pc_sdl2/audio_mix.h") and needs no extra .cpp.
//
// stb_vorbis comes from the vendored decoder in third_party/stb_vorbis,
// reached through the spd_stb_vorbis include directory (cmake/spd_core.cmake)
// like miniz.h: never a parent-relative path. The declarations are included
// header-only below; exactly one TU per binary compiles the implementation
// (src/hal/pc_sdl2/stb_vorbis_impl.cpp for spd_pc, the OGG test itself for the
// test binary), so a TU that only uses the WAV helpers never pulls the decoder
// in.
//
// dr_mp3 follows the same rule through spd_dr_mp3: this header includes only
// its declarations, mp3_impl.cpp compiles the implementation for spd_pc, and
// the MP3 test compiles it itself. Mp3Stream reaches that implementation
// through a small hook table so a TU that merely uses MusicStream (e.g. the
// OGG test) does not need to link dr_mp3 at all.
#ifndef SPD_HAL_PC_SDL2_AUDIO_MIX_H
#define SPD_HAL_PC_SDL2_AUDIO_MIX_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal/hal.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#undef STB_VORBIS_HEADER_ONLY

#include "dr_mp3.h"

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

// ---- container sniffing ------------------------------------------------

// What kind of audio file a byte prefix holds. Detection is by magic, never by
// file extension: the Java asset names are .ogg/.mp3, but a staged copy is
// .wav, and a caller may point at any of them.
enum class AudioContainer { Unknown, Wav, Ogg, Mp3 };

// Classify the first bytes of a file. `buf` may be shorter than a full header:
// only the magic is inspected (RIFF + WAVE at offset 8 needs 12 bytes, an
// ID3v2 tag needs its full 10-byte header, an MPEG frame sync needs 2).
inline AudioContainer audio_container_of(const uint8_t* buf, size_t len) {
	if (!buf) return AudioContainer::Unknown;
	if (len >= 4 && memcmp(buf, "OggS", 4) == 0) return AudioContainer::Ogg;
	if (len >= 12 && memcmp(buf, "RIFF", 4) == 0 &&
	    memcmp(buf + 8, "WAVE", 4) == 0) {
		return AudioContainer::Wav;
	}
	// ID3v2: "ID3" + version + flags + a 4-byte synchsafe size. Requiring the
	// whole 10-byte header keeps a bare "ID3" prefix (or the 4-byte probe an
	// older test passes) from being mistaken for a real tag.
	if (len >= 10 && memcmp(buf, "ID3", 3) == 0) return AudioContainer::Mp3;
	// MPEG audio frame sync: eleven set bits. Every MP3 starts with one after
	// an optional ID3v2 tag, and a frame-synced file without a tag is common.
	if (len >= 2 && buf[0] == 0xFF && (buf[1] & 0xE0) == 0xE0) {
		return AudioContainer::Mp3;
	}
	return AudioContainer::Unknown;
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

// Decode a whole OGG Vorbis file held in memory to one mono int16 buffer at its
// source rate: the OGG twin of decode_wav_to_pcm, for the one-shot sample bank
// (music streams instead of loading the whole track - see OggStream). Every
// channel is averaged, matching the WAV downmix. On HAL_OK *out owns a
// malloc'd buffer the caller frees with sample_pcm_free(). The stream length
// comes from the Ogg granule position, so a truncated file decodes what it has.
inline int decode_ogg_to_pcm(const uint8_t* buf, size_t len, SamplePcm* out) {
	if (out) {
		out->pcm = nullptr;
		out->frames = 0;
		out->rate = 0;
	}
	if (!buf || !out) return HAL_ERR_INVAL;
	if (len == 0 || len > 0x7fffffffu) return HAL_ERR_UNSUPPORTED;

	int error = 0;
	stb_vorbis* v = stb_vorbis_open_memory(buf, (int)len, &error, nullptr);
	if (!v) return HAL_ERR_UNSUPPORTED;  // not OGG, or corrupt

	const stb_vorbis_info info = stb_vorbis_get_info(v);
	const unsigned int total = stb_vorbis_stream_length_in_samples(v);
	if (info.channels < 1 || info.channels > 2 || info.sample_rate == 0 ||
	    total == 0 || total > 0x3fffffffu) {
		stb_vorbis_close(v);
		return HAL_ERR_UNSUPPORTED;
	}

	int16_t* pcm = (int16_t*)malloc((size_t)total * sizeof(int16_t));
	if (!pcm) {
		stb_vorbis_close(v);
		return HAL_ERR_NOMEM;
	}

	int16_t raw[512 * 2];
	int32_t done = 0;
	while (done < (int32_t)total) {
		int want = (int32_t)total - done;
		if (want > 512) want = 512;
		const int got = stb_vorbis_get_samples_short_interleaved(
		    v, info.channels, raw, want * info.channels);
		if (got <= 0) break;
		for (int i = 0; i < got; ++i) {
			int32_t sum = 0;
			for (int c = 0; c < info.channels; ++c) {
				sum += raw[i * info.channels + c];
			}
			pcm[done + i] = clamp16(sum / info.channels);
		}
		done += got;
	}

	stb_vorbis_close(v);
	if (done == 0) {
		free(pcm);
		return HAL_ERR_UNSUPPORTED;
	}
	out->pcm = pcm;
	out->frames = done;
	out->rate = info.sample_rate;
	return HAL_OK;
}

// Decode a whole MP3 file held in memory to one mono int16 buffer at its source
// rate: the MP3 twin of decode_wav_to_pcm/decode_ogg_to_pcm, for the one-shot
// sample bank (music streams instead use Mp3Stream). dr_mp3 decodes to float
// frames; every channel is averaged, matching the WAV/OGG downmix, and the
// result is scaled exactly like them. On HAL_OK *out owns a malloc'd buffer the
// caller frees with sample_pcm_free().
inline int decode_mp3_to_pcm(const uint8_t* buf, size_t len, SamplePcm* out) {
	if (out) {
		out->pcm = nullptr;
		out->frames = 0;
		out->rate = 0;
	}
	if (!buf || !out) return HAL_ERR_INVAL;
	if (len == 0 || len > 0x7fffffffu) return HAL_ERR_UNSUPPORTED;

	drmp3 mp3;
	if (!drmp3_init_memory(&mp3, buf, len, nullptr)) {
		return HAL_ERR_UNSUPPORTED;  // not MP3, or corrupt
	}
	const uint32_t channels = mp3.channels;
	const uint32_t rate = mp3.sampleRate;
	if (channels < 1 || channels > 2 || rate == 0) {
		drmp3_uninit(&mp3);
		return HAL_ERR_UNSUPPORTED;
	}

	const drmp3_uint64 total64 = drmp3_get_pcm_frame_count(&mp3);
	if (total64 == 0 || total64 > 0x3fffffffu) {
		drmp3_uninit(&mp3);
		return HAL_ERR_UNSUPPORTED;
	}
	if (!drmp3_seek_to_pcm_frame(&mp3, 0)) {
		drmp3_uninit(&mp3);
		return HAL_ERR_UNSUPPORTED;
	}
	const uint32_t total = (uint32_t)total64;

	int16_t* pcm = (int16_t*)malloc((size_t)total * sizeof(int16_t));
	if (!pcm) {
		drmp3_uninit(&mp3);
		return HAL_ERR_NOMEM;
	}

	float raw[512 * 2];  // channels is 1 or 2 (checked above)
	uint32_t done = 0;
	while (done < total) {
		uint32_t want = total - done;
		if (want > 512) want = 512;
		const drmp3_uint64 got = drmp3_read_pcm_frames_f32(&mp3, want, raw);
		if (got == 0) break;
		for (uint32_t i = 0; i < (uint32_t)got; ++i) {
			float sum = 0.0f;
			for (uint32_t c = 0; c < channels; ++c) {
				sum += raw[i * channels + c];
			}
			float mono = sum / (float)channels;
			if (mono < -1.0f) mono = -1.0f;
			if (mono > 1.0f) mono = 1.0f;
			pcm[done + i] = clamp16((int32_t)(mono * 32768.0f));
		}
		done += (uint32_t)got;
	}

	drmp3_uninit(&mp3);
	if (done == 0) {
		free(pcm);
		return HAL_ERR_UNSUPPORTED;
	}
	out->pcm = pcm;
	out->frames = (int32_t)done;
	out->rate = rate;
	return HAL_OK;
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

// Root of the ORIGINAL (unconverted) game assets. Mirrors
// hal/asset_io.h's stageRoot(): $SPD_ASSET_STAGE_DIR wins, "assets/generated"
// is the default. This is where the manifest's music/*.ogg live, so it is the
// first place the music open looks for the original before any converted WAV.
inline const char* asset_audio_root() {
	const char* env = getenv("SPD_ASSET_STAGE_DIR");
	if (env && env[0]) return env;
	return "assets/generated";
}

// "<root>/<name>" for an original asset (path unchanged - the extension stays
// .ogg). Empty root = the name alone. False only on overflow.
inline bool original_asset_path(const char* name, const char* root, char* out,
                                size_t cap) {
	if (!name || !out || cap == 0) return false;
	const int n = snprintf(out, cap, "%s%s%s",
	                      (root && root[0]) ? root : "",
	                      (root && root[0]) ? "/" : "", name);
	return n > 0 && (size_t)n < cap;
}

// ---- loop / completion state ------------------------------------------
//
// Java's libGDX Music has setLooping(boolean) and an OnCompletionListener. The
// HAL's music stream is a pull mixer with neither, so each decoder below
// carries this state: a LOOPING stream wraps at the end of its data exactly
// like before; a NON-LOOPING stream stops advancing there and reports
// completed(), which sdl_hal.cpp surfaces to the game through
// hal_audio_music_completed(). The RP2350 keeps the same state in
// src/hal/rp2350/pico_audio.cpp's mix_music.
struct StreamLoop {
	bool looping = true;
	bool completed = false;
};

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

	// Loop/completion control (see StreamLoop above). The default loops, so
	// every existing caller behaves exactly as before; completion is only
	// ever reported for a stream switched to non-looping.
	void set_looping(bool looping) { loop_.looping = looping; }
	bool looping() const { return loop_.looping; }
	bool completed() const { return loop_.completed; }
	void clear_completed() { loop_.completed = false; }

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
	StreamLoop loop_;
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
	loop_.completed = false;  // looping_ persists across opens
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
		if (loop_.completed) break;
		const uint32_t i0 = (uint32_t)pos_;
		const float frac = (float)(pos_ - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= total_frames_) i1 = loop_.looping ? 0 : i0;
		const float a = sample_at(i0);
		const float b = sample_at(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * gain * 32767.0f);
		pos_ += ratio_;
		if (pos_ >= total) {
			if (loop_.looping) {
				while (pos_ >= total) pos_ -= total;
			} else {
				pos_ = total;
				loop_.completed = true;
			}
		}
	}
}

// ---- OGG Vorbis streaming ----------------------------------------------

// Incremental OGG Vorbis reader, the OGG twin of WavStream: stb_vorbis
// decodes the stream in bounded chunks (a track is never loaded whole), the
// frames are downmixed to one mono float stream at the source rate and
// linearly resampled to HAL_AUDIO_RATE, looping at the end of the stream.
// The decoder needs ~172 KB of setup state for a shipped music track, so this
// is a PC-only path - the RP2350 HAL deliberately refuses OGG
// (src/hal/rp2350/pico_audio.cpp).
class OggStream {
public:
	OggStream()
	    : v_(nullptr), channels_(0), rate_(0), total_frames_(0), decoded_(0),
	      pos_(0.0), ratio_(1.0), cache_first_(0), cache_len_(0),
	      head_len_(0) {
		memset(cache_, 0, sizeof(cache_));
		memset(head_cache_, 0, sizeof(head_cache_));
	}
	~OggStream() { close(); }

	OggStream(const OggStream&) = delete;
	OggStream& operator=(const OggStream&) = delete;

	// Open `path` only when it really is OGG Vorbis: the OggS magic is checked
	// first (so a WAV/MP3/garbage file fails fast instead of being scanned),
	// then stb_vorbis parses it. Blocking file I/O, like WavStream::open.
	// Mono/stereo only - the HAL's pull format is mono.
	int open(const char* path);
	void close();

	bool is_open() const { return v_ != nullptr; }
	uint32_t rate() const { return rate_; }
	int channels() const { return channels_; }
	uint32_t total_frames() const { return total_frames_; }  // per channel

	// Loop/completion control (see StreamLoop above).
	void set_looping(bool looping) { loop_.looping = looping; }
	bool looping() const { return loop_.looping; }
	bool completed() const { return loop_.completed; }
	void clear_completed() { loop_.completed = false; }

	// Same contract as WavStream::mix_into: add `frames` mono samples into
	// acc[0..frames), looping at the end of the stream.
	void mix_into(int32_t* acc, int frames, float gain);

private:
	static constexpr uint32_t kCacheFrames = 512;

	void refill(uint32_t first);
	void fill_head();
	float sample_at(uint32_t idx);

	stb_vorbis* v_;
	int         channels_;
	uint32_t    rate_;
	uint32_t    total_frames_;  // samples per channel (Ogg granule position)
	uint32_t    decoded_;       // source frame index the decoder will return next
	double      pos_;           // fractional source frame position
	double      ratio_;         // source frames per HAL output frame
	float       cache_[kCacheFrames];
	uint32_t    cache_first_;
	uint32_t    cache_len_;
	// The window at frame 0, kept for the whole stream. stb_vorbis can only
	// decode forwards, so without it every output frame at the loop point
	// would seek back and forth between the end and the start.
	float       head_cache_[kCacheFrames];
	uint32_t    head_len_;
	StreamLoop  loop_;
};

inline int OggStream::open(const char* path) {
	close();
	if (!path) return HAL_ERR_INVAL;

	// Magic first: stb_vorbis_open_filename would scan a non-OGG file for a
	// page and can read the whole thing before giving up.
	FILE* fp = fopen(path, "rb");
	if (!fp) return HAL_ERR_IO;
	uint8_t magic[4] = {0, 0, 0, 0};
	const size_t got = fread(magic, 1, sizeof(magic), fp);
	fclose(fp);
	if (got != sizeof(magic) ||
	    audio_container_of(magic, sizeof(magic)) != AudioContainer::Ogg) {
		return HAL_ERR_UNSUPPORTED;
	}

	int error = 0;
	v_ = stb_vorbis_open_filename(path, &error, nullptr);
	if (!v_) return HAL_ERR_UNSUPPORTED;  // corrupt OGG, honestly refused

	const stb_vorbis_info info = stb_vorbis_get_info(v_);
	channels_ = info.channels;
	rate_ = info.sample_rate;
	total_frames_ = stb_vorbis_stream_length_in_samples(v_);
	// 0xffffffff is stb's SAMPLE_unknown (truncated / no final page): a
	// stream we cannot loop over is refused rather than played once.
	if (channels_ < 1 || channels_ > 2 || rate_ == 0 || total_frames_ == 0 ||
	    total_frames_ == 0xffffffffu) {
		close();
		return HAL_ERR_UNSUPPORTED;
	}
	decoded_ = 0;
	pos_ = 0.0;
	ratio_ = (double)rate_ / (double)HAL_AUDIO_RATE;
	cache_first_ = 0;
	cache_len_ = 0;
	head_len_ = 0;
	// Prime the first window while the decoder is already at frame 0, so the
	// first mix needs no seek.
	refill(0);
	return HAL_OK;
}

inline void OggStream::close() {
	if (v_) {
		stb_vorbis_close(v_);
		v_ = nullptr;
	}
	channels_ = 0;
	rate_ = 0;
	total_frames_ = 0;
	decoded_ = 0;
	pos_ = 0.0;
	ratio_ = 1.0;
	cache_first_ = 0;
	cache_len_ = 0;
	head_len_ = 0;
	loop_.completed = false;  // looping_ persists across opens
}

// Decode source frames [first, first + kCacheFrames) into cache_. stb_vorbis is
// sequential, so a refill for the next range is a plain decode; only a jump
// costs a seek.
inline void OggStream::refill(uint32_t first) {
	cache_first_ = first;
	cache_len_ = 0;
	if (!v_ || first >= total_frames_) return;

	if (first != decoded_) {
		if (first == 0) {
			if (!stb_vorbis_seek_start(v_)) return;
		} else if (!stb_vorbis_seek(v_, first)) {
			return;
		}
		decoded_ = first;
	}

	uint32_t want = total_frames_ - first;
	if (want > kCacheFrames) want = kCacheFrames;
	int16_t raw[kCacheFrames * 2];  // channels_ is 1 or 2 (checked at open)
	const int got = stb_vorbis_get_samples_short_interleaved(
	    v_, channels_, raw, (int)(want * (uint32_t)channels_));
	if (got <= 0) return;
	for (int i = 0; i < got; ++i) {
		int32_t sum = 0;
		for (int c = 0; c < channels_; ++c) sum += raw[i * channels_ + c];
		cache_[i] = (float)sum / (float)(channels_ * 32768);
	}
	cache_len_ = (uint32_t)got;
	decoded_ = first + (uint32_t)got;
}

// Decode the window at frame 0 once. Seeks (that is the cost), so it only runs
// the first time the loop point is reached.
inline void OggStream::fill_head() {
	head_len_ = 0;
	if (!v_ || !stb_vorbis_seek_start(v_)) return;
	decoded_ = 0;
	uint32_t want = total_frames_;
	if (want > kCacheFrames) want = kCacheFrames;
	int16_t raw[kCacheFrames * 2];
	const int got = stb_vorbis_get_samples_short_interleaved(
	    v_, channels_, raw, (int)(want * (uint32_t)channels_));
	if (got <= 0) return;
	for (int i = 0; i < got; ++i) {
		int32_t sum = 0;
		for (int c = 0; c < channels_; ++c) sum += raw[i * channels_ + c];
		head_cache_[i] = (float)sum / (float)(channels_ * 32768);
	}
	head_len_ = (uint32_t)got;
	decoded_ = head_len_;
}

inline float OggStream::sample_at(uint32_t idx) {
	if (idx >= total_frames_) return 0.0f;
	if (idx >= cache_first_ && idx < cache_first_ + cache_len_) {
		return cache_[idx - cache_first_];
	}
	// The loop point asks for low indices while the main cache holds the end
	// of the stream: serve those from the fixed head window.
	if (idx < kCacheFrames) {
		if (idx >= head_len_) fill_head();
		if (idx < head_len_) return head_cache_[idx];
	}
	refill(idx);
	if (idx >= cache_first_ && idx < cache_first_ + cache_len_) {
		return cache_[idx - cache_first_];
	}
	return 0.0f;
}

inline void OggStream::mix_into(int32_t* acc, int frames, float gain) {
	if (!acc || frames <= 0 || !v_ || total_frames_ == 0) return;
	const double total = (double)total_frames_;
	for (int f = 0; f < frames; ++f) {
		if (loop_.completed) break;
		const uint32_t i0 = (uint32_t)pos_;
		const float frac = (float)(pos_ - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= total_frames_) i1 = loop_.looping ? 0 : i0;
		const float a = sample_at(i0);
		const float b = sample_at(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * gain * 32767.0f);
		pos_ += ratio_;
		if (pos_ >= total) {
			if (loop_.looping) {
				while (pos_ >= total) pos_ -= total;
			} else {
				pos_ = total;
				loop_.completed = true;
			}
		}
	}
}

// ---- MP3 streaming -----------------------------------------------------

// The dr_mp3-dependent half of Mp3Stream lives outside this header (one TU per
// binary compiles dr_mp3; see the file comment), so it is reached through this
// hook table. mp3_impl.cpp installs the spd_pc backend; the MP3 test installs
// its own. A TU that never installs one (e.g. the OGG test, which only uses
// MusicStream) still links: Mp3Stream::open just reports UNSUPPORTED.
struct Mp3StreamOps {
	int (*open)(const char* path, void** state);
	void (*close)(void* state);
	int (*read)(void* state, float* out, int frames);  // mono, source rate
	int (*seek)(void* state, uint32_t frame);
	uint32_t (*rate)(const void* state);
	uint32_t (*frames)(const void* state);
};

inline Mp3StreamOps& mp3_stream_ops() {
	static Mp3StreamOps ops{};
	return ops;
}

// Incremental MP3 reader: dr_mp3 decodes in bounded chunks, the frames are
// downmixed to one mono float stream at the source rate and linearly resampled
// to HAL_AUDIO_RATE, looping at the end - the MP3 twin of WavStream/OggStream.
// The decoder state itself is opaque here; see Mp3StreamOps.
class Mp3Stream {
public:
	Mp3Stream()
	    : state_(nullptr), rate_(0), total_frames_(0), decoded_(0), pos_(0.0),
	      ratio_(1.0), cache_first_(0), cache_len_(0), head_len_(0) {
		memset(cache_, 0, sizeof(cache_));
		memset(head_cache_, 0, sizeof(head_cache_));
	}
	~Mp3Stream() { close(); }

	Mp3Stream(const Mp3Stream&) = delete;
	Mp3Stream& operator=(const Mp3Stream&) = delete;

	// Open `path` only when it really is MP3 (ID3/frame-sync magic first, so a
	// WAV/OGG/garbage file fails fast). Requires an installed backend.
	int open(const char* path);
	void close();

	bool is_open() const { return state_ != nullptr; }
	uint32_t rate() const { return rate_; }
	uint32_t total_frames() const { return total_frames_; }

	// Loop/completion control (see StreamLoop above).
	void set_looping(bool looping) { loop_.looping = looping; }
	bool looping() const { return loop_.looping; }
	bool completed() const { return loop_.completed; }
	void clear_completed() { loop_.completed = false; }

	// Same contract as WavStream::mix_into: add `frames` mono samples into
	// acc[0..frames), looping at the end of the stream.
	void mix_into(int32_t* acc, int frames, float gain);

private:
	static constexpr uint32_t kCacheFrames = 512;

	void refill(uint32_t first);
	void fill_head();
	float sample_at(uint32_t idx);

	void*    state_;
	uint32_t rate_;
	uint32_t total_frames_;
	uint32_t decoded_;  // source frame index the decoder will return next
	double   pos_;      // fractional source frame position
	double   ratio_;    // source frames per HAL output frame
	float    cache_[kCacheFrames];
	uint32_t cache_first_;
	uint32_t cache_len_;
	// The window at frame 0, kept for the loop point (same reason as
	// OggStream: without it every loop would seek back and forth).
	float    head_cache_[kCacheFrames];
	uint32_t head_len_;
	StreamLoop loop_;
};

inline int Mp3Stream::open(const char* path) {
	close();
	if (!path) return HAL_ERR_INVAL;

	// Magic first: dr_mp3 would scan a non-MP3 file looking for a frame.
	FILE* fp = fopen(path, "rb");
	if (!fp) return HAL_ERR_IO;
	uint8_t magic[10] = {0};
	const size_t got = fread(magic, 1, sizeof(magic), fp);
	fclose(fp);
	if (got < 2 || audio_container_of(magic, got) != AudioContainer::Mp3) {
		return HAL_ERR_UNSUPPORTED;
	}

	Mp3StreamOps& ops = mp3_stream_ops();
	if (!ops.open || !ops.close || !ops.read || !ops.seek || !ops.rate ||
	    !ops.frames) {
		return HAL_ERR_UNSUPPORTED;
	}
	void* state = nullptr;
	const int rc = ops.open(path, &state);
	if (rc != HAL_OK) return rc;
	if (!state) return HAL_ERR_UNSUPPORTED;
	state_ = state;
	rate_ = ops.rate(state);
	total_frames_ = ops.frames(state);
	if (rate_ == 0 || total_frames_ == 0) {
		close();
		return HAL_ERR_UNSUPPORTED;
	}

	pos_ = 0.0;
	ratio_ = (double)rate_ / (double)HAL_AUDIO_RATE;
	cache_first_ = 0;
	cache_len_ = 0;
	head_len_ = 0;
	// Force the first refill to seek to frame 0: the backend may have left
	// the decoder at the end after counting frames.
	decoded_ = 0xffffffffu;
	refill(0);
	if (cache_len_ == 0) {
		close();
		return HAL_ERR_UNSUPPORTED;
	}
	return HAL_OK;
}

inline void Mp3Stream::close() {
	if (state_) {
		Mp3StreamOps& ops = mp3_stream_ops();
		if (ops.close) ops.close(state_);
		state_ = nullptr;
	}
	rate_ = 0;
	total_frames_ = 0;
	decoded_ = 0;
	pos_ = 0.0;
	ratio_ = 1.0;
	cache_first_ = 0;
	cache_len_ = 0;
	head_len_ = 0;
	loop_.completed = false;  // looping_ persists across opens
}

inline void Mp3Stream::refill(uint32_t first) {
	cache_first_ = first;
	cache_len_ = 0;
	if (!state_ || first >= total_frames_) return;

	Mp3StreamOps& ops = mp3_stream_ops();
	if (first != decoded_) {
		if (!ops.seek || ops.seek(state_, first) != HAL_OK) return;
		decoded_ = first;
	}

	uint32_t want = total_frames_ - first;
	if (want > kCacheFrames) want = kCacheFrames;
	float raw[kCacheFrames];
	const int got = ops.read ? ops.read(state_, raw, (int)want) : 0;
	if (got <= 0) return;
	for (int i = 0; i < got; ++i) cache_[i] = raw[i];
	cache_len_ = (uint32_t)got;
	decoded_ = first + cache_len_;
}

inline void Mp3Stream::fill_head() {
	head_len_ = 0;
	if (!state_) return;
	Mp3StreamOps& ops = mp3_stream_ops();
	if (!ops.seek || ops.seek(state_, 0) != HAL_OK) return;
	decoded_ = 0;
	uint32_t want = total_frames_;
	if (want > kCacheFrames) want = kCacheFrames;
	float raw[kCacheFrames];
	const int got = ops.read ? ops.read(state_, raw, (int)want) : 0;
	if (got <= 0) return;
	for (int i = 0; i < got; ++i) head_cache_[i] = raw[i];
	head_len_ = (uint32_t)got;
	decoded_ = head_len_;
}

inline float Mp3Stream::sample_at(uint32_t idx) {
	if (idx >= total_frames_) return 0.0f;
	if (idx >= cache_first_ && idx < cache_first_ + cache_len_) {
		return cache_[idx - cache_first_];
	}
	if (idx < kCacheFrames) {
		if (idx >= head_len_) fill_head();
		if (idx < head_len_) return head_cache_[idx];
	}
	refill(idx);
	if (idx >= cache_first_ && idx < cache_first_ + cache_len_) {
		return cache_[idx - cache_first_];
	}
	return 0.0f;
}

inline void Mp3Stream::mix_into(int32_t* acc, int frames, float gain) {
	if (!acc || frames <= 0 || !state_ || total_frames_ == 0) return;
	const double total = (double)total_frames_;
	for (int f = 0; f < frames; ++f) {
		if (loop_.completed) break;
		const uint32_t i0 = (uint32_t)pos_;
		const float frac = (float)(pos_ - (double)i0);
		uint32_t i1 = i0 + 1;
		if (i1 >= total_frames_) i1 = loop_.looping ? 0 : i0;
		const float a = sample_at(i0);
		const float b = sample_at(i1);
		acc[f] += (int32_t)((a + (b - a) * frac) * gain * 32767.0f);
		pos_ += ratio_;
		if (pos_ >= total) {
			if (loop_.looping) {
				while (pos_ >= total) pos_ -= total;
			} else {
				pos_ = total;
				loop_.completed = true;
			}
		}
	}
}

// ---- music stream facade ------------------------------------------------

// The music stream the HAL pumps: the ORIGINAL OGG or MP3 when it exists, else
// the converted WAV. For a Java asset name ("music/caves_1.ogg") the order is:
//   1. the name itself (an absolute path or an already-resolved file),
//   2. "<asset root>/<name>" - the original manifest asset
//      (asset_audio_root(): $SPD_ASSET_STAGE_DIR or assets/generated),
//   3. WavStream::open(name) - the ".wav" sibling, then the WAV staged under
//      $SPD_AUDIO_STAGE_DIR ("assets/audio"), i.e. tools/convert_audio.py.
// So with both trees staged the original OGG/MP3 wins; with only the converted
// WAV present the old behaviour is unchanged.
class MusicStream {
public:
	MusicStream() = default;
	~MusicStream() { close(); }

	MusicStream(const MusicStream&) = delete;
	MusicStream& operator=(const MusicStream&) = delete;

	// `asset_root` overrides asset_audio_root() (tests pass a temp tree).
	int open(const char* path, const char* asset_root = nullptr);
	void close() {
		ogg_.close();
		mp3_.close();
		wav_.close();
	}

	bool is_open() const {
		return ogg_.is_open() || mp3_.is_open() || wav_.is_open();
	}
	// Which decoder the last successful open picked (OGG, then MP3, then WAV).
	bool ogg_active() const { return ogg_.is_open(); }
	bool mp3_active() const { return mp3_.is_open(); }

	// Loop/completion control (see StreamLoop above): the setting survives
	// open()/close() so a playlist can keep a stream non-looping across
	// tracks; completion clears when the stream closes.
	void set_looping(bool looping) {
		looping_ = looping;
		wav_.set_looping(looping);
		ogg_.set_looping(looping);
		mp3_.set_looping(looping);
	}
	bool looping() const { return looping_; }
	bool completed() const {
		return wav_.completed() || ogg_.completed() || mp3_.completed();
	}
	// Consume the completion event (hal_audio_music_completed() is one-shot).
	void clear_completed() {
		wav_.clear_completed();
		ogg_.clear_completed();
		mp3_.clear_completed();
	}

	void mix_into(int32_t* acc, int frames, float gain) {
		if (ogg_.is_open()) {
			ogg_.mix_into(acc, frames, gain);
		} else if (mp3_.is_open()) {
			mp3_.mix_into(acc, frames, gain);
		} else {
			wav_.mix_into(acc, frames, gain);
		}
	}

private:
	WavStream wav_;
	OggStream ogg_;
	Mp3Stream mp3_;
	bool looping_ = true;
};

inline int MusicStream::open(const char* path, const char* asset_root) {
	close();
	if (!path) return HAL_ERR_INVAL;

	// 1/2. the original OGG or MP3, first at the given path, then in the
	// manifest tree. OGG is checked first so an .ogg name keeps its decoder.
	int rc = ogg_.open(path);
	if (rc != HAL_OK) rc = mp3_.open(path);
	if (rc != HAL_OK) {
		char candidate[512];
		const char* root = asset_root ? asset_root : asset_audio_root();
		if (original_asset_path(path, root, candidate, sizeof(candidate))) {
			rc = ogg_.open(candidate);
			if (rc != HAL_OK) rc = mp3_.open(candidate);
		}
	}
	if (rc == HAL_OK) return HAL_OK;

	// 3. the converted WAV (sibling, then the audio staging tree).
	return wav_.open(path);
}

}  // namespace pc_audio
}  // namespace hal
}  // namespace spd

#endif  // SPD_HAL_PC_SDL2_AUDIO_MIX_H
