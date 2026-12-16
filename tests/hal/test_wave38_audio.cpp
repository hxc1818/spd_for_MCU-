// Headless tests for the Wave 38 audio path.
//
// WHAT THIS PINS
//  1. The WAV header parser over real-world variants: canonical PCM, an extra
//     JUNK chunk, an odd-sized chunk with its pad byte, truncated data, and
//     the rejects (data before fmt, zero rate, 3 channels, compressed,
//     undersized frame stride).
//  2. The whole-file decoder into the sample bank: mono 16-bit, stereo
//     downmix, 8-bit unsigned, a file whose data chunk is shorter than
//     declared, and the error returns (non-RIFF, zero frames).
//  3. Bank lookup by id: an unknown / out-of-range / empty slot is "missing"
//     (the mixer plays silence, never a tone), a loaded slot returns its PCM.
//  4. Voice math: the source-rate + pitch step and the de-click envelope.
//  5. The conversion tool's name mapping (mirrored in C++): .ogg/.mp3 ->
//     .wav and the staged "<root>/<relative>.wav" path.
//  6. Sample::idFor maps the Java Assets.Sounds paths to the HAL ids the bank
//     is keyed by (0..Sounds.all count-1).
//
// SDL-free by construction: everything exercised here is header-inline
// (hal/pc_sdl2/audio_mix.h, noosa/audio/audio_pump.h), so no audio device and
// no backend TU is linked - only the headless HAL stub.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "hal/hal.h"
#include "hal/pc_sdl2/audio_mix.h"

#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/audio/audio_pump.h"

using spd::hal::pc_audio::decode_wav_to_pcm;
using spd::hal::pc_audio::SamplePcm;
using spd::hal::pc_audio::sample_bank_find;
using spd::hal::pc_audio::sample_pcm_free;
using spd::hal::pc_audio::sample_voice_envelope;
using spd::hal::pc_audio::sample_voice_step;
using spd::hal::pc_audio::WavInfo;
using spd::hal::pc_audio::wav_name_for;
using spd::hal::pc_audio::wav_parse_header;
using spd::hal::pc_audio::staged_wav_path;

using spd::game::com::watabou::noosa::Sample;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, float tol, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > tol) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, (double)got,
		             (double)want);
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got '%s', want '%s')\n", what, got,
		             want);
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

// Append a canonical 44-byte RIFF/WAVE header for PCM.
void append_wav_header(std::vector<uint8_t>& out, uint16_t channels,
                       uint32_t rate, uint16_t bits, uint32_t data_bytes) {
	uint8_t h[44];
	const uint16_t block = (uint16_t)(channels * ((bits + 7) / 8));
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
	out.insert(out.end(), h, h + sizeof(h));
}

void append_le16(std::vector<uint8_t>& out, int16_t v) {
	uint8_t b[2];
	put_le16(b, (uint16_t)v);
	out.push_back(b[0]);
	out.push_back(b[1]);
}

// Mono 16-bit WAV from int16 samples.
std::vector<uint8_t> make_wav16(const int16_t* samples, int count,
                               uint32_t rate = HAL_AUDIO_RATE) {
	std::vector<uint8_t> out;
	append_wav_header(out, 1, rate, 16, (uint32_t)(count * 2));
	for (int i = 0; i < count; ++i) append_le16(out, samples[i]);
	return out;
}

}  // namespace

int main() {
	// ---- 1. header variants -------------------------------------------
	WavInfo info;
	std::memset(&info, 0, sizeof(info));

	std::vector<uint8_t> canonical;
	append_wav_header(canonical, 2, 44100, 16, 1000);
	check(wav_parse_header(canonical.data(), canonical.size(), &info) == 1,
	      "canonical header parses");
	check(info.format_tag == 1 && info.channels == 2 && info.rate == 44100 &&
	          info.bits == 16 && info.block_align == 4 &&
	          info.data_offset == 44 && info.data_bytes == 1000,
	      "parsed header fields");

	// A JUNK chunk before fmt shifts the data offset.
	std::vector<uint8_t> with_junk;
	with_junk.resize(12);
	std::memcpy(with_junk.data(), "RIFF", 4);
	put_le32(with_junk.data() + 4, 0);
	std::memcpy(with_junk.data() + 8, "WAVE", 4);
	with_junk.resize(20);
	std::memcpy(with_junk.data() + 12, "JUNK", 4);
	put_le32(with_junk.data() + 16, 4);
	with_junk.resize(24, 0xAA);
	with_junk.insert(with_junk.end(), canonical.begin() + 12,
	                 canonical.end());
	check(wav_parse_header(with_junk.data(), with_junk.size(), &info) == 1,
	      "JUNK chunk is skipped");
	check(info.data_offset == 44 + 12, "JUNK chunk shifts the data offset");

	// Odd-sized chunk: the parser must skip the pad byte too.
	std::vector<uint8_t> odd;
	odd.resize(12);
	std::memcpy(odd.data(), "RIFF", 4);
	put_le32(odd.data() + 4, 0);
	std::memcpy(odd.data() + 8, "WAVE", 4);
	odd.resize(20);
	std::memcpy(odd.data() + 12, "JUNK", 4);
	put_le32(odd.data() + 16, 3);
	odd.resize(24, 1);  // 3 bytes + pad
	odd.insert(odd.end(), canonical.begin() + 12, canonical.end());
	check(wav_parse_header(odd.data(), odd.size(), &info) == 1,
	      "odd-sized chunk skipped with padding");

	// The data chunk only has to be reached, not contained: mono 16-bit header
	// declaring 100 bytes with only one frame actually present.
	std::vector<uint8_t> truncated;
	append_wav_header(truncated, 1, HAL_AUDIO_RATE, 16, 100);
	append_le16(truncated, 1234);
	check(wav_parse_header(truncated.data(), truncated.size(), &info) == 1,
	      "truncated data still parses the header");
	check(info.data_bytes == 100, "declared data size is kept");

	check(wav_parse_header(canonical.data(), 10, &info) == 0,
	      "short header is rejected");
	std::vector<uint8_t> bad = canonical;
	bad[0] = 'X';
	check(wav_parse_header(bad.data(), bad.size(), &info) == 0,
	      "bad RIFF magic is rejected");
	bad = canonical;
	bad[20] = 2;  // ADPCM
	check(wav_parse_header(bad.data(), bad.size(), &info) == 0,
	      "compressed format is rejected");
	bad.clear();
	append_wav_header(bad, 3, 44100, 16, 100);
	check(wav_parse_header(bad.data(), bad.size(), &info) == 0,
	      "3 channels is rejected");
	bad.clear();
	append_wav_header(bad, 1, 0, 16, 100);
	check(wav_parse_header(bad.data(), bad.size(), &info) == 0,
	      "zero rate is rejected");
	bad.clear();
	append_wav_header(bad, 2, 44100, 16, 100);
	put_le16(bad.data() + 32, 1);  // stride smaller than 2ch * 16-bit
	check(wav_parse_header(bad.data(), bad.size(), &info) == 0,
	      "undersized frame stride is rejected");

	// data before fmt is unusable
	std::vector<uint8_t> order;
	order.resize(12);
	std::memcpy(order.data(), "RIFF", 4);
	put_le32(order.data() + 4, 0);
	std::memcpy(order.data() + 8, "WAVE", 4);
	order.resize(20);
	std::memcpy(order.data() + 12, "data", 4);
	put_le32(order.data() + 16, 16);
	order.insert(order.end(), canonical.begin() + 12, canonical.begin() + 36);
	check(wav_parse_header(order.data(), order.size(), &info) == 0,
	      "data before fmt is rejected");

	// ---- 2. whole-file decode -----------------------------------------
	SamplePcm pcm;
	int16_t ramp[8];
	for (int i = 0; i < 8; ++i) ramp[i] = (int16_t)(i * 1000 - 3000);
	std::vector<uint8_t> mono = make_wav16(ramp, 8);
	check(decode_wav_to_pcm(mono.data(), mono.size(), &pcm) == HAL_OK,
	      "mono 16-bit decodes");
	check(pcm.frames == 8 && pcm.rate == HAL_AUDIO_RATE && pcm.pcm != nullptr,
	      "decoded frame count and rate");
	bool exact = true;
	for (int i = 0; i < 8; ++i) {
		if (pcm.pcm[i] != ramp[i]) exact = false;
	}
	check(exact, "mono 16-bit samples round-trip exactly");
	sample_pcm_free(&pcm);
	check(pcm.pcm == nullptr && pcm.frames == 0, "free zeroes the struct");
	sample_pcm_free(&pcm);  // double free must be a no-op

	// Stereo downmix: (1000 + 3000) / 2 = 2000.
	std::vector<uint8_t> stereo;
	append_wav_header(stereo, 2, HAL_AUDIO_RATE, 16, 8);
	append_le16(stereo, 1000);
	append_le16(stereo, 3000);
	append_le16(stereo, -1000);
	append_le16(stereo, -3000);
	check(decode_wav_to_pcm(stereo.data(), stereo.size(), &pcm) == HAL_OK,
	      "stereo 16-bit decodes");
	check(pcm.frames == 2, "stereo frames are halved");
	checkNear((float)pcm.pcm[0], 2000.0f, 2.0f, "stereo downmix averages");
	checkNear((float)pcm.pcm[1], -2000.0f, 2.0f, "stereo downmix is signed");
	sample_pcm_free(&pcm);

	// 8-bit unsigned: 0x80 is silence, 0xFF is the positive maximum.
	std::vector<uint8_t> pcm8;
	append_wav_header(pcm8, 1, HAL_AUDIO_RATE, 8, 2);
	pcm8.push_back(0x80);
	pcm8.push_back(0xFF);
	check(decode_wav_to_pcm(pcm8.data(), pcm8.size(), &pcm) == HAL_OK,
	      "8-bit decodes");
	check(pcm.frames == 2, "8-bit frame count");
	checkEq(pcm.pcm[0], 0, "8-bit silence is 128");
	check(pcm.pcm[1] > 32000 && pcm.pcm[1] <= 32767, "8-bit maximum is loud");
	sample_pcm_free(&pcm);

	// Declared data longer than the buffer: decode what is really there.
	check(decode_wav_to_pcm(truncated.data(), truncated.size(), &pcm) == HAL_OK,
	      "truncated data decodes what is present");
	checkEq(pcm.frames, 1, "truncated data clamps to available frames");
	sample_pcm_free(&pcm);

	check(decode_wav_to_pcm(canonical.data(), canonical.size(), &pcm) ==
	          HAL_ERR_UNSUPPORTED,
	      "header without data bytes is unsupported");
	check(pcm.pcm == nullptr && pcm.frames == 0, "failed decode leaves empty");

	uint8_t garbage[16] = {0};
	check(decode_wav_to_pcm(garbage, sizeof(garbage), &pcm) ==
	          HAL_ERR_UNSUPPORTED,
	      "garbage is rejected");
	check(decode_wav_to_pcm(nullptr, 0, &pcm) == HAL_ERR_INVAL,
	      "null buffer is invalid");
	check(decode_wav_to_pcm(mono.data(), mono.size(), nullptr) == HAL_ERR_INVAL,
	      "null output is invalid");

	// A zero-frame data chunk is unsupported, not a crash.
	std::vector<uint8_t> empty;
	append_wav_header(empty, 1, HAL_AUDIO_RATE, 16, 0);
	check(decode_wav_to_pcm(empty.data(), empty.size(), &pcm) ==
	          HAL_ERR_UNSUPPORTED,
	      "zero frames is unsupported");

	// ---- 3. bank lookup -----------------------------------------------
	SamplePcm bank[4];
	std::memset(bank, 0, sizeof(bank));
	check(sample_bank_find(bank, 4, 0) == nullptr, "empty slot is missing");
	check(sample_bank_find(bank, 4, -1) == nullptr, "negative id is missing");
	check(sample_bank_find(bank, 4, 4) == nullptr, "out-of-range id is missing");
	check(sample_bank_find(nullptr, 4, 0) == nullptr, "null bank is missing");

	int16_t voice_pcm[2] = {100, -100};
	bank[2].pcm = voice_pcm;
	bank[2].frames = 2;
	bank[2].rate = HAL_AUDIO_RATE;
	check(sample_bank_find(bank, 4, 2) == &bank[2], "loaded id is found");
	check(sample_bank_find(bank, 4, 3) == nullptr,
	      "the neighbour of a loaded id stays missing");
	bank[2].frames = 0;
	check(sample_bank_find(bank, 4, 2) == nullptr,
	      "zero-frame slot is missing");
	bank[2].frames = 2;
	bank[2].rate = 0;
	check(sample_bank_find(bank, 4, 2) == nullptr, "zero-rate slot is missing");

	// ---- 4. voice math ------------------------------------------------
	checkNear((float)sample_voice_step(HAL_AUDIO_RATE, 1.0f), 1.0f, 1e-6f,
	          "same rate at nominal pitch is 1:1");
	checkNear((float)sample_voice_step(44100, 1.0f), 2.0f, 1e-6f,
	          "44.1 kHz source is 2:1");
	checkNear((float)sample_voice_step(HAL_AUDIO_RATE, 2.0f), 2.0f, 1e-6f,
	          "pitch 2 doubles the step");
	checkNear((float)sample_voice_step(HAL_AUDIO_RATE, 0.5f), 0.5f, 1e-6f,
	          "pitch 0.5 halves the step");
	checkNear((float)sample_voice_step(HAL_AUDIO_RATE, 0.0f), 1.0f, 1e-6f,
	          "zero pitch falls back to 1.0");
	checkNear((float)sample_voice_step(0, 1.0f), 1.0f, 1e-6f,
	          "zero source rate falls back to the HAL rate");

	checkNear(sample_voice_envelope(0, 1000.0, 64), 0.0f, 1e-6f,
	          "envelope starts at zero");
	checkNear(sample_voice_envelope(32, 1000.0, 64), 0.5f, 1e-6f,
	          "envelope ramps in linearly");
	checkNear(sample_voice_envelope(64, 1000.0, 64), 1.0f, 1e-6f,
	          "envelope reaches full");
	checkNear(sample_voice_envelope(200, 32.0, 64), 0.5f, 1e-6f,
	          "envelope ramps out at the end");
	checkNear(sample_voice_envelope(200, 0.0, 64), 0.0f, 1e-6f,
	          "envelope ends at zero");
	checkNear(sample_voice_envelope(200, 1000.0, 0), 1.0f, 1e-6f,
	          "zero fade length is no envelope");

	// ---- 5. conversion name mapping ------------------------------------
	char name[64];
	check(wav_name_for("sounds/click.mp3", name, sizeof(name)) == true,
	      "mp3 maps to wav");
	checkStr(name, "sounds/click.wav", "mp3 keeps the relative path");
	check(wav_name_for("music/theme_1.ogg", name, sizeof(name)) == true,
	      "ogg maps to wav");
	checkStr(name, "music/theme_1.wav", "ogg keeps the relative path");
	std::memset(name, 'Z', sizeof(name));
	name[sizeof(name) - 1] = 0;
	check(wav_name_for("music/theme_1.wav", name, sizeof(name)) == false,
	      "already-wav has nothing to map");
	checkStr(name, "music/theme_1.wav",
	         "a refused mapping leaves the output untouched");
	check(wav_name_for("sounds/click.txt", name, sizeof(name)) == false,
	      "unknown extension is refused");
	check(wav_name_for(nullptr, name, sizeof(name)) == false,
	      "null name is refused");
	check(wav_name_for("sounds/click.mp3", name, 4) == false,
	      "short output buffer is refused");

	check(staged_wav_path("sounds/click.mp3", "assets/audio", name,
	                      sizeof(name)) == true,
	      "staged path builds");
	checkStr(name, "assets/audio/sounds/click.wav", "staged path layout");
	check(staged_wav_path("music/theme_1.ogg", "", name, sizeof(name)) == true,
	      "empty root builds the bare name");
	checkStr(name, "music/theme_1.wav", "empty root has no separator");
	check(staged_wav_path("music/theme_1.ogg", nullptr, name, sizeof(name)) ==
	          true,
	      "null root builds the bare name");
	check(staged_wav_path("music/theme_1.wav", "assets/audio", name,
	                      sizeof(name)) == false,
	      "non-converted name has no staged path");

	// The game-side mirror (audio_pump.h) must agree with the HAL helper.
	char mirror[64];
	check(spd::game::com::watabou::noosa::audio_detail::audioWavName(
	          "sounds/hit.mp3", mirror, sizeof(mirror)) == true,
	      "game mirror maps mp3");
	checkStr(mirror, "sounds/hit.wav", "game mirror result");
	check(spd::game::com::watabou::noosa::audio_detail::stagedAudioPath(
	          "music/caves_1.ogg", "assets/audio", mirror, sizeof(mirror)) ==
	          true,
	      "game mirror builds a staged path");
	checkStr(mirror, "assets/audio/music/caves_1.wav",
	         "game mirror layout matches the tool");

	// ---- 6. Java sound ids -> HAL ids ----------------------------------
	int sound_count = 0;
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets::Sounds::all(
	    &sound_count);
	checkEq(sound_count, 67, "Assets.Sounds.all has the 67 Java sounds");
	checkEq(Sample::idFor("sounds/click.mp3"), 0, "click is id 0");
	checkEq(Sample::idFor("sounds/mine.mp3"), sound_count - 1,
	        "mine is the last id");
	checkEq(Sample::idFor("sounds/nope.mp3"), -1, "unknown path is -1");
	checkEq(Sample::idFor(nullptr), -1, "null path is -1");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave38 audio: all %d checks passed\n", g_checks);
	return 0;
}
