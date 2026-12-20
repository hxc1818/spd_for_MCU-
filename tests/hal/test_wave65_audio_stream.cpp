// Wave 65 lane C tests: the music-stream tail - looping, completion and the
// per-source gain - across the HAL and the noosa Music facade.
//
// WHAT THIS PINS
//  1. MusicStream: a stream loops by default (libGDX's initial setLooping
//     state); switched to non-looping it plays its data once, reports
//     completed(), stops advancing and stays silent; clear_completed()
//     consumes the event. The gain argument scales the mixed source.
//  2. The HAL music state: looping reaches the stub (a looping stream never
//     reports completion), hal_audio_music_completed() is a one-shot event,
//     and the per-source gain clamps to 0..1.
//  3. The Game poll: a non-looping playlist track completing advances Music's
//     queue through Game::update() (the OnCompletionListener seam), and no
//     completion means no advance.
//  4. The fade gain: fadeOut() lowers hal_audio_music_volume() monotonically
//     while volumeWithFade() follows the Java envelope, and opening the next
//     track re-arms the gain.
//  5. Sample pause/resume maps onto the HAL voice-pool pause, and unload by
//     asset id is forwarded (the stub bank has nothing to unload).
//
// Links spd_core + spd_hal_stub, not pc_sdl2, so it compiles the vendored
// stb_vorbis implementation itself (exactly one TU per binary) for
// MusicStream's OGG half; no audio device is involved.

#include <cstdint>
#include <cstdio>
#include <cstring>

// Third-party decoder implementation for this binary (needed by
// MusicStream::mix_into even though this test only opens WAV files). It is
// unmodified C compiled here as C++: silence its one warning around the
// include, exactly like tests/hal/test_wave41_ogg.cpp.
#if defined(__GNUC__)  // clang defines it too and understands these pragmas
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtautological-compare"
#endif
#include "stb_vorbis.c"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
// The stb_vorbis implementation defines short macros named C, L and R for
// channel masks. C collides with `template <class C, ...>` in headers included
// afterwards (src/compat/java_list.h), so drop them here.
#undef C
#undef L
#undef R

#include "hal/hal.h"
#include "hal_stub.h"
#include "hal/pc_sdl2/audio_mix.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/audio/Sample.h"

// Wave 65 lane C hook, defined in tests/hal/hal_stub.cpp. hal_stub.h is not
// owned by this lane, so the declaration lives here (C linkage like every
// other stub hook).
extern "C" void hal_stub_complete_music(void);

using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::noosa::Sample;
using spd::hal::pc_audio::MusicStream;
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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// Mixed PCM goes through float scaling (/32768 then *32767), so it is off by
// up to one LSB: compare with a small tolerance like test_pc_audio_mix.cpp.
void checkPcm(int got, int want, const char* what) {
	++g_checks;
	const int diff = got > want ? got - want : want - got;
	if (diff > 2) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got '%s', want '%s')\n",
		             what, got, want);
		++g_failures;
	}
}

// Game exposes update() as protected; this subclass makes the exact frame
// update (Music.update, the HAL completion poll, Sample.update) callable.
class PollGame : public Game {
public:
	PollGame() : Game(nullptr, 64, 64) {}
	using Game::update;
};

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

// Canonical 44-byte RIFF/WAVE header for mono PCM.
size_t make_wav_header(uint8_t* h, uint32_t rate, uint16_t bits,
                       uint32_t data_bytes) {
	const uint16_t block = (uint16_t)(bits / 8);
	std::memcpy(h, "RIFF", 4);
	put_le32(h + 4, 36 + data_bytes);
	std::memcpy(h + 8, "WAVE", 4);
	std::memcpy(h + 12, "fmt ", 4);
	put_le32(h + 16, 16);
	put_le16(h + 20, 1);  // PCM
	put_le16(h + 22, 1);  // mono
	put_le32(h + 24, rate);
	put_le32(h + 28, rate * block);
	put_le16(h + 32, block);
	put_le16(h + 34, bits);
	std::memcpy(h + 36, "data", 4);
	put_le32(h + 40, data_bytes);
	return 44;
}

// Write a mono 16-bit PCM WAV. Returns false on I/O failure.
bool write_test_wav(const char* path, uint32_t rate, const int16_t* samples,
                    int count) {
	FILE* f = std::fopen(path, "wb");
	if (!f) return false;
	uint8_t h[44];
	make_wav_header(h, rate, 16, (uint32_t)(count * 2));
	std::fwrite(h, 1, sizeof(h), f);
	for (int i = 0; i < count; ++i) {
		uint8_t b[2];
		put_le16(b, (uint16_t)samples[i]);
		std::fwrite(b, 1, 2, f);
	}
	std::fclose(f);
	return true;
}

}  // namespace

int main() {
	const char* tmp = "test_wave65_audio_stream_tmp.wav";
	int16_t ramp[8];
	for (int i = 0; i < 8; ++i) ramp[i] = (int16_t)((i + 1) * 1000);
	check(write_test_wav(tmp, HAL_AUDIO_RATE, ramp, 8), "temp wav written");

	// ---------------------------------------------- 1. stream completion
	{
		MusicStream music;
		checkEq(music.open(tmp), HAL_OK, "MusicStream opens the wav");
		check(music.looping(), "a stream loops by default");
		check(!music.completed(), "a fresh stream has not completed");

		int32_t looping[16];
		std::memset(looping, 0, sizeof(looping));
		music.mix_into(looping, 16, 1.0f);
		check(!music.completed(), "a looping stream never completes");
		checkPcm(looping[8], 1000, "a looping stream wraps at the end");

		music.close();
		checkEq(music.open(tmp), HAL_OK, "MusicStream reopens");
		music.set_looping(false);
		check(!music.looping(), "set_looping(false) is remembered");

		int32_t once[16];
		std::memset(once, 0, sizeof(once));
		music.mix_into(once, 16, 1.0f);
		check(music.completed(), "a non-looping stream completes at the end");
		checkPcm(once[0], 1000, "the first source frame plays");
		checkPcm(once[7], 8000, "the last source frame plays");
		checkPcm(once[8], 0, "a completed stream does not wrap");

		int32_t after[4] = {7, 7, 7, 7};
		music.mix_into(after, 4, 1.0f);
		check(after[0] == 7 && after[3] == 7,
		      "a completed stream adds nothing");

		music.clear_completed();
		check(!music.completed(), "clear_completed consumes the event");
		music.close();
	}

	// ---------------------------------------------- 2. per-source gain
	{
		WavStream stream;
		checkEq(stream.open(tmp), HAL_OK, "WavStream opens the wav");
		int32_t full[8];
		std::memset(full, 0, sizeof(full));
		stream.mix_into(full, 8, 1.0f);
		stream.close();

		checkEq(stream.open(tmp), HAL_OK, "WavStream reopens");
		int32_t half[8];
		std::memset(half, 0, sizeof(half));
		stream.mix_into(half, 8, 0.5f);
		bool scaled = true;
		for (int i = 0; i < 8; ++i) {
			const int want = full[i] / 2;
			const int diff = half[i] > want ? half[i] - want : want - half[i];
			if (diff > 2) scaled = false;
		}
		check(scaled, "the gain argument scales the music source");
		stream.close();
	}
	std::remove(tmp);

	// ---------------------------------------------- 3. HAL music state
	hal_audio_set_enabled(1);
	hal_audio_set_volume(1.0f);
	checkNear(hal_audio_music_volume(), 1.0f, "music gain starts at unity");
	checkEq(hal_audio_music_completed(), 0, "no completion without a stream");
	hal_audio_music_set_volume(2.0f);
	checkNear(hal_audio_music_volume(), 1.0f, "music gain clamps high");
	hal_audio_music_set_volume(-1.0f);
	checkNear(hal_audio_music_volume(), 0.0f, "music gain clamps low");
	hal_audio_music_set_volume(1.0f);
	checkEq(hal_audio_unload_sample(-1), HAL_ERR_INVAL,
	        "an out-of-range sample id is rejected");

	Music& music = Music::instance();
	music.reset();
	music.enable(true);
	music.volume(1.0f);
	Game::elapsed = 0.0f;
	hal_stub_reset_time();

	// Looping reaches the HAL: a looping stream ignores the track's end.
	music.play("music/loop.ogg", true);
	check(music.isPlaying(), "a looping track plays");
	hal_stub_complete_music();
	checkEq(hal_audio_music_completed(), 0,
	        "a looping stream reports no completion");

	// Non-looping reaches it too, as a one-shot event.
	music.play("music/once.ogg", false);
	hal_stub_complete_music();
	checkEq(hal_audio_music_completed(), 1,
	        "Music forwards looping=false to the HAL");
	checkEq(hal_audio_music_completed(), 0, "the completion event is one-shot");

	// ---------------------------------------------- 4. the Game poll
	{
		const char* tracks[] = {"music/a.ogg", "music/b.ogg"};
		const float all[] = {1.0f, 1.0f};
		music.playTracks(tracks, all, 2, false);
		checkStr(music.currentTrack().c_str(), "music/a.ogg",
		         "the playlist starts on the first track");

		PollGame game;
		game.setFrameDelta(0.0f);
		hal_stub_complete_music();
		game.update();
		checkStr(music.currentTrack().c_str(), "music/b.ogg",
		         "the Game poll advances the playlist");
		checkStr(hal_stub_music_path(), "music/b.ogg",
		         "the HAL opens the next track");

		game.update();
		checkStr(music.currentTrack().c_str(), "music/b.ogg",
		         "no completion, no advance");
	}

	// ---------------------------------------------- 5. the fade gain
	music.reset();
	music.enable(true);
	music.volume(1.0f);
	music.play("music/fade.ogg");
	Game::elapsed = 0.0f;
	checkNear(hal_audio_music_volume(), 1.0f, "a new track starts at full gain");

	music.fadeOut(1.0f, nullptr);
	Game::elapsed = 0.25f;
	music.update();
	checkNear(hal_audio_music_volume(), 0.75f, "the fade lowers the music gain");
	const float first = hal_audio_music_volume();
	Game::elapsed = 0.25f;
	music.update();
	check(hal_audio_music_volume() < first, "the music gain keeps decreasing");
	checkNear(music.volumeWithFade(), 0.5f, "the Java envelope agrees");

	Game::elapsed = 0.75f;
	music.update();
	checkNear(music.volumeWithFade(), 1.0f, "the fade is over");
	music.play("music/after.ogg");
	checkNear(hal_audio_music_volume(), 1.0f,
	          "opening the next track re-arms the gain");

	// ---------------------------------------------- 6. Sample pause/unload
	Sample& sample = Sample::instance();
	sample.pause();
	checkEq(hal_audio_samples_paused(), 1,
	        "Sample::pause freezes the HAL voice pool");
	sample.resume();
	checkEq(hal_audio_samples_paused(), 0, "Sample::resume continues it");
	sample.unload("sounds/click.mp3");
	checkEq(hal_audio_unload_sample(0), HAL_ERR_NOENT,
	        "the stub bank has nothing to unload");

	music.reset();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave65 audio stream: all %d checks passed\n", g_checks);
	return 0;
}
