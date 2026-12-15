// Headless tests for the pure audio-mixer helpers in
// src/hal/pc_sdl2/audio_mix.h.
//
// WHAT THIS PINS
//  1. Tone synthesis is deterministic: the triangle wave stays in range and
//     the phase step scales linearly with frequency and pitch (invalid pitch
//     falls back to 1.0).
//  2. The int16 saturator clamps instead of wrapping.
//  3. WAV header parsing accepts a canonical PCM header, skips odd-sized
//     chunks with their padding byte, and rejects garbage / unsupported
//     formats.
//  4. Sample decoding covers 8/16/24/32-bit PCM and 32-bit float.
//  5. WavStream streams a real file written to disk, loops at the end,
//     resamples 44.1 kHz down to HAL_AUDIO_RATE, and is silent once closed.
//
// SDL-free by construction: tests link spd_hal_stub, not the pc_sdl2 backend,
// so everything exercised here lives in the header, not in sdl_hal.cpp.

#include "hal/pc_sdl2/audio_mix.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "hal/hal.h"

using spd::hal::pc_audio::clamp16;
using spd::hal::pc_audio::phase_increment;
using spd::hal::pc_audio::triangle_wave;
using spd::hal::pc_audio::wav_decode_sample;
using spd::hal::pc_audio::wav_parse_header;
using spd::hal::pc_audio::WavInfo;
using spd::hal::pc_audio::WavStream;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkNear(float got, float want, float tol, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > tol) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

void put_le16(uint8_t* p, uint16_t v) {
	p[0] = (uint8_t)(v & 0xff);
	p[1] = (uint8_t)(v >> 8);
}

void put_le32(uint8_t* p, uint32_t v) {
	p[0] = (uint8_t)(v & 0xff);
	p[1] = (uint8_t)((v >> 8) & 0xff);
	p[2] = (uint8_t)((v >> 16) & 0xff);
	p[3] = (uint8_t)((v >> 24) & 0xff);
}

// Canonical 44-byte RIFF/WAVE header for PCM. Returns its length.
size_t make_wav_header(uint8_t* h, uint16_t channels, uint32_t rate,
                       uint16_t bits, uint32_t data_bytes) {
	const uint16_t block = (uint16_t)(channels * (bits / 8));
	std::memcpy(h, "RIFF", 4);
	put_le32(h + 4, 36 + data_bytes);
	std::memcpy(h + 8, "WAVE", 4);
	std::memcpy(h + 12, "fmt ", 4);
	put_le32(h + 16, 16);
	put_le16(h + 20, 1);  // PCM
	put_le16(h + 22, channels);
	put_le32(h + 24, rate);
	put_le32(h + 28, rate * block);
	put_le16(h + 32, block);
	put_le16(h + 34, bits);
	std::memcpy(h + 36, "data", 4);
	put_le32(h + 40, data_bytes);
	return 44;
}

// Write a mono 16-bit PCM WAV. Returns the path, or nullptr on I/O failure.
const char* write_test_wav(const char* path, uint32_t rate,
                           const int16_t* samples, int count) {
	FILE* f = std::fopen(path, "wb");
	if (!f) return nullptr;
	uint8_t h[44];
	make_wav_header(h, 1, rate, 16, (uint32_t)(count * 2));
	std::fwrite(h, 1, sizeof(h), f);
	for (int i = 0; i < count; ++i) {
		uint8_t b[2];
		put_le16(b, (uint16_t)samples[i]);
		std::fwrite(b, 1, 2, f);
	}
	std::fclose(f);
	return path;
}

}  // namespace

int main() {
	// ---- 1. tone synthesis --------------------------------------------
	bool tone_ok = true;
	for (uint32_t p = 0; p < 0x10000u; p += 97u) {
		const uint32_t phase = p * 65537u;  // wraps on purpose
		const int32_t v = triangle_wave(phase);
		if (v < -16384 || v >= 16384) tone_ok = false;
		if (triangle_wave(phase) != v) tone_ok = false;
	}
	check(tone_ok, "triangle wave stays in range and is deterministic");
	check(triangle_wave(0) == -16384, "triangle starts at the bottom");
	check(triangle_wave(0x40000000u) == 0, "triangle crosses zero at a quarter");
	check(triangle_wave(0x80000000u) == 16383, "triangle peaks at half phase");

	// ---- 2. phase increments ------------------------------------------
	const uint32_t base = phase_increment(440, 1.0f);
	check(base > 0, "phase step is positive");
	checkNear((float)phase_increment(440, 2.0f), (float)base * 2.0f, 2.0f,
	          "pitch 2 doubles the phase step");
	checkNear((float)phase_increment(440, 0.5f), (float)base * 0.5f, 2.0f,
	          "pitch 0.5 halves the phase step");
	check(phase_increment(440, 0.0f) == base, "zero pitch falls back to 1.0");
	check(phase_increment(440, std::numeric_limits<float>::quiet_NaN()) == base,
	      "NaN pitch falls back to 1.0");
	check(phase_increment(440, 1.0f) < phase_increment(880, 1.0f),
	      "higher frequency steps faster");

	// ---- 3. saturator -------------------------------------------------
	check(clamp16(40000) == 32767, "clamp16 saturates high");
	check(clamp16(-40000) == -32768, "clamp16 saturates low");
	check(clamp16(1234) == 1234, "clamp16 passes in-range values");

	// ---- 4. WAV header parsing ----------------------------------------
	uint8_t hdr[64];
	WavInfo info;
	std::memset(&info, 0, sizeof(info));
	const size_t hlen = make_wav_header(hdr, 2, 44100, 16, 1000);
	check(wav_parse_header(hdr, hlen, &info) == 1, "canonical header parses");
	check(info.format_tag == 1 && info.channels == 2 &&
	      info.rate == 44100 && info.bits == 16 &&
	      info.block_align == 4 && info.data_offset == 44 &&
	      info.data_bytes == 1000, "parsed header fields");

	check(wav_parse_header(hdr, 10, &info) == 0, "short header is rejected");
	uint8_t bad[64];
	std::memcpy(bad, hdr, hlen);
	bad[0] = 'X';
	check(wav_parse_header(bad, hlen, &info) == 0, "bad RIFF magic is rejected");
	std::memcpy(bad, hdr, hlen);
	bad[20] = 2;  // ADPCM
	check(wav_parse_header(bad, hlen, &info) == 0, "compressed format is rejected");
	std::memcpy(bad, hdr, hlen);
	make_wav_header(bad, 3, 44100, 16, 1000);
	check(wav_parse_header(bad, hlen, &info) == 0, "3 channels is rejected");
	make_wav_header(bad, 1, 0, 16, 1000);
	check(wav_parse_header(bad, hlen, &info) == 0, "zero rate is rejected");
	make_wav_header(bad, 2, 44100, 16, 1000);
	put_le16(bad + 32, 1);  // frame stride smaller than 2ch * 16-bit
	check(wav_parse_header(bad, hlen, &info) == 0,
	      "undersized frame stride is rejected");

	// A data chunk before fmt is unusable.
	uint8_t order[64];
	std::memcpy(order, "RIFF", 4);
	put_le32(order + 4, 0);
	std::memcpy(order + 8, "WAVE", 4);
	std::memcpy(order + 12, "data", 4);
	put_le32(order + 16, 16);
	std::memcpy(order + 20, hdr + 12, 24);  // fmt chunk placed afterwards
	check(wav_parse_header(order, 44, &info) == 0, "data before fmt is rejected");

	// An odd-sized chunk must be skipped together with its padding byte.
	uint8_t odd[128];
	std::memcpy(odd, "RIFF", 4);
	put_le32(odd + 4, 0);
	std::memcpy(odd + 8, "WAVE", 4);
	std::memcpy(odd + 12, "JUNK", 4);
	put_le32(odd + 16, 3);
	odd[20] = 1;
	odd[21] = 2;
	odd[22] = 3;
	odd[23] = 0;  // pad
	uint8_t inner[44];
	make_wav_header(inner, 1, 22050, 8, 10);
	std::memcpy(odd + 24, inner + 12, 32);  // fmt + data chunks only
	check(wav_parse_header(odd, 24 + 32, &info) == 1,
	      "odd-sized chunk skipped with padding");

	// ---- 5. sample decoding -------------------------------------------
	uint8_t p8 = 0x80;
	check(wav_decode_sample(&p8, 1, 8) == 0.0f, "8-bit silence is 128");
	p8 = 0xFF;
	checkNear(wav_decode_sample(&p8, 1, 8), 127.0f / 128.0f, 1e-6f,
	          "8-bit maximum");
	uint8_t p16[2] = { 0x00, 0x40 };
	checkNear(wav_decode_sample(p16, 1, 16), 0.5f, 1e-6f, "16-bit half scale");
	p16[0] = 0x00;
	p16[1] = 0x80;
	checkNear(wav_decode_sample(p16, 1, 16), -1.0f, 1e-6f, "16-bit minimum");
	uint8_t p24[3] = { 0x00, 0x00, 0x40 };
	checkNear(wav_decode_sample(p24, 1, 24), 0.5f, 1e-6f, "24-bit half scale");
	p24[0] = 0x00;
	p24[1] = 0x00;
	p24[2] = 0x80;
	checkNear(wav_decode_sample(p24, 1, 24), -1.0f, 1e-6f, "24-bit minimum");
	uint8_t p32[4] = { 0x00, 0x00, 0x00, 0x40 };
	checkNear(wav_decode_sample(p32, 1, 32), 0.5f, 1e-6f, "32-bit half scale");
	uint8_t pf[4] = { 0x00, 0x00, 0x80, 0x3e };  // 0.25f
	checkNear(wav_decode_sample(pf, 3, 32), 0.25f, 1e-6f, "float32 decodes");

	// ---- 6. streaming from a real file --------------------------------
	const char* tmp = "test_pc_audio_mix_tmp.wav";
	check(write_test_wav(tmp, HAL_AUDIO_RATE, nullptr, 0) == tmp,
	      "empty wav written");
	WavStream stream;
	check(stream.open(tmp) == HAL_ERR_UNSUPPORTED,
	      "empty data chunk is unsupported");
	std::remove(tmp);

	check(stream.open("definitely_missing_file.wav") == HAL_ERR_IO,
	      "missing file is an I/O error");

	int16_t ramp[8];
	for (int i = 0; i < 8; ++i) ramp[i] = (int16_t)(i * 1000);
	check(write_test_wav(tmp, HAL_AUDIO_RATE, ramp, 8) != nullptr,
	      "temp wav written");
	check(stream.open(tmp) == HAL_OK, "WavStream opens a real file");
	check(stream.is_open(), "WavStream reports open");

	int32_t acc[16];
	std::memset(acc, 0, sizeof(acc));
	stream.mix_into(acc, 16, 1.0f);  // 8 source frames, then loop
	for (int i = 0; i < 8; ++i) {
		checkNear((float)acc[i], (float)ramp[i], 2.0f,
		          "WavStream passes source samples");
		checkNear((float)acc[i + 8], (float)ramp[i], 2.0f,
		          "WavStream loops at the end");
	}
	stream.close();
	check(!stream.is_open(), "WavStream closes");
	int32_t after[4] = { 7, 7, 7, 7 };
	stream.mix_into(after, 4, 1.0f);
	check(after[0] == 7 && after[3] == 7, "closed WavStream is silent");

	// 44.1 kHz -> 22.05 kHz is exactly 2:1, so output n is source frame 2n.
	int16_t ramp44[8];
	for (int i = 0; i < 8; ++i) ramp44[i] = (int16_t)(i * 1000);
	check(write_test_wav(tmp, 44100, ramp44, 8) != nullptr,
	      "44.1 kHz wav written");
	WavStream fast;
	check(fast.open(tmp) == HAL_OK, "44.1 kHz stream opens");
	int32_t acc44[4];
	std::memset(acc44, 0, sizeof(acc44));
	fast.mix_into(acc44, 4, 1.0f);
	checkNear((float)acc44[0], 0.0f, 2.0f, "resample starts at frame 0");
	checkNear((float)acc44[1], 2000.0f, 2.0f, "resample picks every other frame");
	checkNear((float)acc44[2], 4000.0f, 2.0f, "resample frame 4");
	checkNear((float)acc44[3], 6000.0f, 2.0f, "resample frame 6");
	fast.close();
	std::remove(tmp);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pc audio mix: all %d checks passed\n", g_checks);
	return 0;
}
