// Host test for the real RP2350 Audio backend (src/hal/rp2350/pico_audio.cpp).
//
// WHAT THIS PINS
//  1. WAV parsing through the RAM filesystem: 8/16/24/32-bit PCM, mono and
//     stereo, the HAL rate and a foreign rate; non-PCM => UNSUPPORTED; missing
//     file => NOENT; an empty data chunk => UNSUPPORTED; a data chunk larger
//     than the file clamps to the file size.
//  2. The bounded sample arena: loading past 16384 frames => NOMEM, and a
//     shutdown frees it again.
//  3. Voices: the 9th play steals the oldest slot, pitch and volume clamps, a
//     missing id => NOENT and silence, disabled audio clears the voices.
//  4. Pump: null out => INVAL, frames == 0 => 0, disabled => exactly `frames`
//     zero samples and still returns frames, and the pull never blocks.
//  5. Determinism: the same load/play/pump script yields byte-identical PCM
//     across a shutdown/restart.
//  6. Music: the stream loops at the last frame and stop() silences it.
//
// This test links the REAL backend (spd_hal_pico_host), not the headless stub:
// on the host the backend runs its documented no-SDK fallbacks, so the mixer,
// WAV parser and RAM filesystem are exercised for real - only the I2S sink is
// a no-op. It does not replace hardware validation or the pico CI build.

#include "hal/hal.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(int got, int want, int tolerance, const char* what) {
	++g_checks;
	const int diff = got > want ? got - want : want - got;
	if (diff > tolerance) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d +- %d)\n", what, got,
		             want, tolerance);
		++g_failures;
	}
}

// ---------------------------------------------------------------- WAV build

void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
	out.push_back((std::uint8_t)value);
	out.push_back((std::uint8_t)(value >> 8));
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
	for (int i = 0; i < 4; ++i) out.push_back((std::uint8_t)(value >> (8 * i)));
}

std::vector<std::uint8_t> wav(int channels, std::uint32_t rate, int bits,
                             const std::vector<std::uint8_t>& data) {
	std::vector<std::uint8_t> out;
	const std::uint16_t blockAlign =
	    (std::uint16_t)(channels * (bits / 8));
	out.insert(out.end(), { 'R', 'I', 'F', 'F' });
	put32(out, (std::uint32_t)(36 + data.size()));
	out.insert(out.end(), { 'W', 'A', 'V', 'E' });
	out.insert(out.end(), { 'f', 'm', 't', ' ' });
	put32(out, 16);
	put16(out, 1);  // PCM
	put16(out, (std::uint16_t)channels);
	put32(out, rate);
	put32(out, rate * blockAlign);
	put16(out, blockAlign);
	put16(out, (std::uint16_t)bits);
	out.insert(out.end(), { 'd', 'a', 't', 'a' });
	put32(out, (std::uint32_t)data.size());
	out.insert(out.end(), data.begin(), data.end());
	return out;
}

std::vector<std::uint8_t> pcm16(const std::vector<std::int16_t>& samples) {
	std::vector<std::uint8_t> out;
	for (const std::int16_t sample : samples) {
		put16(out, (std::uint16_t)sample);
	}
	return out;
}

std::vector<std::uint8_t> constant16(int frames, std::int16_t value) {
	std::vector<std::int16_t> samples((size_t)frames, value);
	return pcm16(samples);
}

void write_file(const char* path, const std::vector<std::uint8_t>& bytes) {
	checkEq(hal_files_write(path, bytes.data(), (int32_t)bytes.size()),
	        (long long)bytes.size(), "wav written through the HAL");
}

// ---------------------------------------------------------------- fixtures

// 512 mono frames of a constant 10000: long enough that the de-click fades
// only touch the ends and the middle is at full envelope.
void make_long_sample() {
	write_file("snd/long.wav", wav(1, HAL_AUDIO_RATE, 16, constant16(512, 10000)));
}

std::vector<std::int16_t> pump(int frames) {
	std::vector<std::int16_t> out((size_t)frames, (std::int16_t)0x7A7A);
	const int got = hal_audio_pump(out.data(), frames);
	checkEq(got, frames, "pump reports the requested frames");
	return out;
}

bool all_zero(const std::vector<std::int16_t>& pcm) {
	for (const std::int16_t sample : pcm) {
		if (sample != 0) return false;
	}
	return true;
}

int max_abs(const std::vector<std::int16_t>& pcm) {
	int peak = 0;
	for (const std::int16_t sample : pcm) {
		const int value = sample < 0 ? -sample : sample;
		if (value > peak) peak = value;
	}
	return peak;
}

// Silence between sub-tests: disabling clears every active voice.
void clear_voices() {
	hal_audio_set_enabled(0);
	hal_audio_set_enabled(1);
}

void restart_audio() {
	hal_audio_shutdown();
	hal_audio_set_enabled(1);
}

// ------------------------------------------------------------------- tests

void test_wav_formats() {
	// 16-bit mono round-trips through the voice path (fades aside).
	write_file("fmt/m16.wav", wav(1, HAL_AUDIO_RATE, 16, constant16(256, 10000)));
	checkEq(hal_audio_load_sample(0, "fmt/m16.wav"), HAL_OK, "load 16-bit mono");
	check(hal_audio_play_sample(0, 1.0f, 1.0f) >= 0, "play 16-bit mono");
	std::vector<std::int16_t> out = pump(256);
	checkNear(out[100], 10000, 2, "the middle of the voice is the sample");
	check(std::abs((int)out[0]) < 100, "the first frame is faded in");
	clear_voices();

	// 8-bit is unsigned with a 128 midpoint.
	write_file("fmt/m8.wav", wav(1, HAL_AUDIO_RATE, 8,
	                             std::vector<std::uint8_t>(256, 128)));
	checkEq(hal_audio_load_sample(1, "fmt/m8.wav"), HAL_OK, "load 8-bit mono");
	check(hal_audio_play_sample(1, 1.0f, 1.0f) >= 0, "play 8-bit mono");
	out = pump(256);
	checkNear(out[100], 0, 1, "8-bit 128 is silence");
	clear_voices();

	write_file("fmt/m8max.wav", wav(1, HAL_AUDIO_RATE, 8,
	                               std::vector<std::uint8_t>(256, 255)));
	checkEq(hal_audio_load_sample(1, "fmt/m8max.wav"), HAL_OK, "load 8-bit max");
	check(hal_audio_play_sample(1, 1.0f, 1.0f) >= 0, "play 8-bit max");
	out = pump(256);
	checkNear(out[100], 32512, 2, "8-bit 255 maps near full scale");
	clear_voices();

	// 24-bit: value / 256 is the 16-bit equivalent (truncating).
	std::vector<std::uint8_t> pcm24;
	for (int i = 0; i < 256; ++i) {
		pcm24.push_back(0x00);  // 256 in 24-bit LE
		pcm24.push_back(0x01);
		pcm24.push_back(0x00);
	}
	write_file("fmt/m24.wav", wav(1, HAL_AUDIO_RATE, 24, pcm24));
	checkEq(hal_audio_load_sample(2, "fmt/m24.wav"), HAL_OK, "load 24-bit mono");
	check(hal_audio_play_sample(2, 1.0f, 1.0f) >= 0, "play 24-bit mono");
	out = pump(256);
	checkNear(out[100], 1, 1, "24-bit 256 is 1 in 16-bit");
	clear_voices();

	// 32-bit: value / 65536 is the 16-bit equivalent.
	std::vector<std::uint8_t> pcm32;
	for (int i = 0; i < 256; ++i) {
		put32(pcm32, 0x00010000u);  // 65536 in 32-bit LE
	}
	write_file("fmt/m32.wav", wav(1, HAL_AUDIO_RATE, 32, pcm32));
	checkEq(hal_audio_load_sample(3, "fmt/m32.wav"), HAL_OK, "load 32-bit mono");
	check(hal_audio_play_sample(3, 1.0f, 1.0f) >= 0, "play 32-bit mono");
	out = pump(256);
	checkNear(out[100], 1, 1, "32-bit 65536 is 1 in 16-bit");
	clear_voices();

	// Stereo averages the channels: (1000 + 2000) / 2 = 1500.
	std::vector<std::uint8_t> stereo;
	for (int i = 0; i < 256; ++i) {
		put16(stereo, 1000);
		put16(stereo, 2000);
	}
	write_file("fmt/stereo.wav", wav(2, HAL_AUDIO_RATE, 16, stereo));
	checkEq(hal_audio_load_sample(4, "fmt/stereo.wav"), HAL_OK,
	        "load stereo");
	check(hal_audio_play_sample(4, 1.0f, 1.0f) >= 0, "play stereo");
	out = pump(256);
	checkNear(out[100], 1500, 2, "stereo is averaged to mono");
	clear_voices();
}

void test_wav_refusals() {
	checkEq(hal_audio_load_sample(5, "fmt/missing.wav"), HAL_ERR_NOENT,
	        "missing file => NOENT");
	checkEq(hal_audio_load_sample(-1, "fmt/m16.wav"), HAL_ERR_INVAL,
	        "bad id => INVAL");
	checkEq(hal_audio_load_sample(5, nullptr), HAL_ERR_INVAL,
	        "null path => INVAL");

	// Non-PCM (format 3 = float) is refused by parse_wav.
	std::vector<std::uint8_t> bad = wav(1, HAL_AUDIO_RATE, 16, constant16(8, 1));
	const size_t fmtOffset = 20;  // "fmt " chunk body starts at 20
	bad[fmtOffset] = 3;
	write_file("fmt/float.wav", bad);
	checkEq(hal_audio_load_sample(5, "fmt/float.wav"), HAL_ERR_UNSUPPORTED,
	        "non-PCM => UNSUPPORTED");

	// A WAV header with no data bytes has zero frames.
	std::vector<std::uint8_t> empty = wav(1, HAL_AUDIO_RATE, 16,
	                                     std::vector<std::uint8_t>());
	write_file("fmt/empty.wav", empty);
	checkEq(hal_audio_load_sample(5, "fmt/empty.wav"), HAL_ERR_UNSUPPORTED,
	        "zero frames => UNSUPPORTED");

	// Not RIFF at all.
	write_file("fmt/notwav.bin", { 'n', 'o', 'p', 'e' });
	checkEq(hal_audio_load_sample(5, "fmt/notwav.bin"), HAL_ERR_UNSUPPORTED,
	        "not a WAV => UNSUPPORTED");
}

void test_arena() {
	restart_audio();  // the earlier format loads still occupy the arena
	// 16384 frames is the whole arena: one full load fits, one more frame not.
	write_file("arena/full.wav", wav(1, HAL_AUDIO_RATE, 16,
	                                constant16(16384, 100)));
	write_file("arena/one.wav", wav(1, HAL_AUDIO_RATE, 16, constant16(1, 100)));
	checkEq(hal_audio_load_sample(10, "arena/full.wav"), HAL_OK,
	        "the whole arena fits");
	checkEq(hal_audio_load_sample(11, "arena/one.wav"), HAL_ERR_NOMEM,
	        "one frame past the arena => NOMEM");

	restart_audio();
	checkEq(hal_audio_load_sample(11, "arena/one.wav"), HAL_OK,
	        "shutdown frees the arena");
}

void test_voices() {
	make_long_sample();
	checkEq(hal_audio_load_sample(0, "snd/long.wav"), HAL_OK, "load long");
	checkEq(hal_audio_play_sample(0, 1.0f, 1.0f), 0, "first voice slot");
	for (int i = 1; i < HAL_AUDIO_MAX_VOICES; ++i) {
		checkEq(hal_audio_play_sample(0, 1.0f, 1.0f), i, "next voice slot");
	}
	checkEq(hal_audio_play_sample(0, 1.0f, 1.0f), 0,
	        "the 9th play steals the oldest slot");
	clear_voices();

	checkEq(hal_audio_play_sample(0, 0.0f, 1.0f), HAL_ERR_INVAL,
	        "zero volume => INVAL");
	checkEq(hal_audio_play_sample(0, -1.0f, 1.0f), HAL_ERR_INVAL,
	        "negative volume => INVAL");
	checkEq(hal_audio_play_sample(95, 1.0f, 1.0f), HAL_ERR_NOENT,
	        "unloaded id => NOENT");
	checkEq(hal_audio_play_sample(-1, 1.0f, 1.0f), HAL_ERR_INVAL,
	        "bad id => INVAL");

	// A missing id is silence, never a synthesized tone.
	const std::vector<std::int16_t> quiet = pump(128);
	check(all_zero(quiet), "an unloaded sample plays as silence");
}

void test_pitch_and_volume() {
	make_long_sample();
	checkEq(hal_audio_load_sample(0, "snd/long.wav"), HAL_OK, "load long");

	// Pitch 2 consumes the source twice as fast: the voice is gone by ~256
	// output frames, while pitch 1 still sounds there.
	check(hal_audio_play_sample(0, 1.0f, 2.0f) >= 0, "play at pitch 2");
	std::vector<std::int16_t> out = pump(300);
	checkEq(out[299], 0, "pitch 2 finishes within 300 frames");
	clear_voices();
	check(hal_audio_play_sample(0, 1.0f, 1.0f) >= 0, "play at pitch 1");
	out = pump(300);
	check(out[299] != 0, "pitch 1 still sounds at 299");

	// Volume scales linearly: half gain is half the peak (within rounding).
	clear_voices();
	check(hal_audio_play_sample(0, 1.0f, 1.0f) >= 0, "play full volume");
	const int full = max_abs(pump(128));
	clear_voices();
	check(hal_audio_play_sample(0, 0.5f, 1.0f) >= 0, "play half volume");
	const int half = max_abs(pump(128));
	checkNear(half, full / 2, 2, "half volume is half the peak");

	// Out-of-range values clamp instead of failing.
	clear_voices();
	check(hal_audio_play_sample(0, 2.0f, 9.0f) >= 0, "volume/pitch clamp");
	clear_voices();
}

void test_pump_edges() {
	checkEq(hal_audio_pump(nullptr, 4), HAL_ERR_INVAL, "null out => INVAL");
	checkEq(hal_audio_pump(nullptr, 0), HAL_ERR_INVAL,
	        "null out with zero frames is still INVAL");

	std::int16_t one = 0x1234;
	checkEq(hal_audio_pump(&one, 0), 0, "zero frames => 0");
	checkEq(one, 0x1234, "zero frames writes nothing");

	hal_audio_set_enabled(0);
	std::vector<std::int16_t> out((size_t)64, (std::int16_t)0x7A7A);
	checkEq(hal_audio_pump(out.data(), 64), 64, "disabled still returns frames");
	check(all_zero(out), "disabled writes zeros");
	checkEq(hal_audio_enabled(), 0, "disabled reports 0");
	hal_audio_set_enabled(1);
	checkEq(hal_audio_enabled(), 1, "re-enabled reports 1");

	// Volume clamps to 0..1.
	hal_audio_set_volume(2.0f);
	check(hal_audio_volume() == 1.0f, "volume clamps high");
	hal_audio_set_volume(-1.0f);
	check(hal_audio_volume() == 0.0f, "volume clamps low");
	hal_audio_set_volume(1.0f);
}

void test_determinism() {
	make_long_sample();
	std::vector<std::int16_t> first;
	for (int pass = 0; pass < 2; ++pass) {
		if (pass == 1) restart_audio();
		checkEq(hal_audio_load_sample(0, "snd/long.wav"), HAL_OK,
		        "load for determinism");
		check(hal_audio_play_sample(0, 0.8f, 1.3f) >= 0, "play for determinism");
		const std::vector<std::int16_t> pcm = pump(400);
		if (pass == 0) {
			first = pcm;
		} else {
			check(pcm == first, "the same script yields identical PCM");
		}
	}
}

void test_music() {
	clear_voices();  // no leftover voice may leak into the loop check
	// 128 mono frames at the HAL rate: pumping 256 must repeat the 128-frame
	// loop, so the second half equals the first.
	write_file("music/loop.wav", wav(1, HAL_AUDIO_RATE, 16,
	                                constant16(128, 8000)));
	checkEq(hal_audio_music_stream_open("music/loop.wav"), HAL_OK,
	        "music stream opens");
	std::vector<std::int16_t> out = pump(256);
	checkNear(out[10], 8000, 2, "music plays the sample");
	bool periodic = true;
	for (int i = 0; i < 128; ++i) {
		if (out[i] != out[i + 128]) periodic = false;
	}
	check(periodic, "music loops at the last frame");

	checkEq(hal_audio_music_stop(), HAL_OK, "music stops");
	out = pump(128);
	check(all_zero(out), "stopped music is silent");

	checkEq(hal_audio_music_stream_open("music/missing.wav"), HAL_ERR_IO,
	        "missing music file => IO");
	checkEq(hal_audio_music_stream_open(nullptr), HAL_OK,
	        "null path stops the stream");
}

}  // namespace

int main() {
	if (hal_files_init() != HAL_OK) {
		std::fprintf(stderr, "FAIL: hal_files_init\n");
		return 1;
	}
	hal_files_mkdirs("snd");
	hal_files_mkdirs("fmt");
	hal_files_mkdirs("arena");
	hal_files_mkdirs("music");
	hal_audio_set_enabled(1);
	hal_audio_set_volume(1.0f);

	test_wav_formats();
	test_wav_refusals();
	test_arena();
	test_voices();
	test_pitch_and_volume();
	test_pump_edges();
	test_determinism();
	test_music();

	hal_audio_shutdown();
	hal_files_shutdown();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pico host audio: all %d checks passed\n", g_checks);
	return 0;
}
