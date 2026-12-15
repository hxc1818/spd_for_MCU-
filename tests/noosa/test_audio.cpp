// Tests for the noosa Audio facade over the HAL Audio group.
//
// WHAT THIS PINS
//  1. enable()/isEnabled() and volume() round-trip through the HAL master
//     switch/gain, including the 0..1 clamp (and NaN -> 0).
//  2. Sample::play() forwards to hal_audio_play_sample only when enabled, and
//     collapses every HAL failure to -1. Delayed SFX fire after game time.
//  3. Music path bookkeeping: play opens the stream, pause closes it, resume
//     reopens the same path, stop closes it, and enable(false)/enable(true)
//     stop/replay the remembered track.
//  4. update() pumps the HAL PULL queue exactly once per real-time tick, with
//     the frame count derived from the clock (0.02 s at 22050 Hz = 441), and
//     chunks long ticks (0.04 s = 882 = 512 + 370).
//  5. reset() clears the remembered track, the delayed queue and the pump
//     clock/accumulator.
//
// The headless HAL stub supplies the clock and the audio counters; there is no
// audio device anywhere in this test.

#include <cstdio>
#include <cstring>
#include <limits>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/Game.h"

using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Music;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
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

}  // namespace

int main() {
	Music& music = Music::instance();
	Sample& sample = Sample::instance();

	// ---------------------------------------------------------------- 1
	music.reset();
	sample.reset();
	music.enable(true);
	sample.enable(true);
	music.volume(1.0f);
	sample.volume(1.0f);
	checkEq(hal_audio_enabled(), 1, "audio starts enabled");
	checkNear(hal_audio_volume(), 1.0f, "audio starts at full volume");

	music.enable(false);
	check(!music.isEnabled(), "Music::enable(false) updates the facade");
	checkEq(hal_audio_enabled(), 0, "Music::enable(false) reaches the HAL");
	music.enable(true);
	check(music.isEnabled(), "Music::enable(true) updates the facade");
	checkEq(hal_audio_enabled(), 1, "Music::enable(true) reaches the HAL");

	music.volume(0.25f);
	checkNear(music.volume(), 0.25f, "Music::volume round-trips");
	checkNear(hal_audio_volume(), 0.25f, "Music::volume reaches the HAL");
	music.volume(2.0f);
	checkNear(hal_audio_volume(), 1.0f, "Music volume clamps high");
	music.volume(-3.0f);
	checkNear(hal_audio_volume(), 0.0f, "Music volume clamps low");
	music.volume(1.0f);

	sample.enable(false);
	check(!sample.isEnabled(), "Sample::enable(false) updates the facade");
	checkEq(hal_audio_enabled(), 0, "Sample::enable(false) reaches the HAL");
	sample.enable(true);
	checkEq(hal_audio_enabled(), 1, "Sample::enable(true) reaches the HAL");

	sample.volume(0.5f);
	checkNear(sample.volume(), 0.5f, "Sample::volume round-trips");
	checkNear(hal_audio_volume(), 0.5f, "Sample::volume reaches the HAL");
	sample.volume(std::numeric_limits<float>::quiet_NaN());  // clamped, not propagated
	checkNear(hal_audio_volume(), 0.0f, "NaN volume becomes 0");
	sample.volume(1.0f);

	// ---------------------------------------------------------------- 2
	sample.enable(true);
	hal_audio_set_enabled(1);
	int samples = hal_stub_sample_count();

	const int handle = sample.play(3);
	check(handle >= 0, "Sample::play returns a voice handle");
	checkEq(hal_stub_sample_count(), samples + 1, "Sample::play reaches the HAL");

	sample.enable(false);
	checkEq(sample.play(4), -1, "disabled Sample::play returns -1");
	checkEq(hal_stub_sample_count(), samples + 1, "disabled play does not reach the HAL");
	sample.enable(true);

	checkEq(sample.play(-1), -1, "bad sample id returns -1");
	checkEq(sample.play(5, 0.0f), -1, "zero volume returns -1");
	checkEq(hal_stub_sample_count(), samples + 1, "failed plays are not counted");

	// Delayed SFX: queued now, fired once Game::elapsed catches up.
	Game::elapsed = 0.1f;
	sample.playDelayed(7, 0.25f);
	sample.update();
	checkEq(hal_stub_sample_count(), samples + 1, "delayed sample not fired early");
	Game::elapsed = 0.2f;
	sample.update();
	checkEq(hal_stub_sample_count(), samples + 2, "delayed sample fires on time");

	// reset() drops the queue: ten seconds later it must still not fire.
	sample.playDelayed(8, 5.0f);
	sample.reset();
	Game::elapsed = 10.0f;
	sample.update();
	checkEq(hal_stub_sample_count(), samples + 2, "reset clears delayed samples");

	// ---------------------------------------------------------------- 3
	music.reset();
	hal_audio_music_stop();
	music.enable(true);

	music.play("music/title.ogg");
	check(music.isPlaying(), "play() opens the stream");
	checkStr(hal_stub_music_path(), "music/title.ogg", "play() stores the path");

	music.pause();
	check(music.paused(), "pause() sets the paused flag");
	check(!music.isPlaying(), "paused music is not playing");
	checkStr(hal_stub_music_path(), "", "pause() closes the HAL stream");

	music.resume();
	check(!music.paused(), "resume() clears the paused flag");
	check(music.isPlaying(), "resume() reopens the stream");
	checkStr(hal_stub_music_path(), "music/title.ogg", "resume() reopens the same path");

	music.stop();
	check(!music.isPlaying(), "stop() stops playback");
	checkStr(hal_stub_music_path(), "", "stop() closes the HAL stream");

	music.play("music/a.ogg");
	music.enable(false);
	check(!music.isPlaying(), "disable stops playing music");
	checkStr(hal_stub_music_path(), "", "disable closes the HAL stream");
	music.play("music/b.ogg");  // remembered, but not opened while disabled
	checkStr(hal_stub_music_path(), "", "disabled play() does not open the stream");
	music.enable(true);
	check(music.isPlaying(), "enable(true) replays the remembered track");
	checkStr(hal_stub_music_path(), "music/b.ogg", "enable(true) reopens the last path");

	// ---------------------------------------------------------------- 4
	int16_t buffer[8];
	for (int i = 0; i < 8; i++) buffer[i] = 0x7fff;
	checkEq(hal_audio_pump(buffer, 8), 8, "hal_audio_pump reports frames written");
	bool silent = true;
	for (int i = 0; i < 8; i++) {
		if (buffer[i] != 0) silent = false;
	}
	check(silent, "hal_audio_pump writes silence");
	checkEq(hal_audio_pump(nullptr, 4), HAL_ERR_INVAL, "null pump buffer is rejected");
	checkEq(hal_audio_pump(buffer, -1), HAL_ERR_INVAL, "negative frame count is rejected");

	music.reset();       // also invalidates the pump clock
	hal_stub_reset_time();
	music.update();      // primes the clock, pumps nothing
	const int pumps = hal_stub_pump_calls();

	hal_stub_advance_ms(20);  // 0.020 s * 22050 = 441 frames
	music.update();
	checkEq(hal_stub_pump_calls(), pumps + 1, "one pump per clock tick");
	checkEq(hal_stub_last_pump_frames(), 441, "pump size follows the clock");
	sample.update();  // same tick: the second update must not pump again
	checkEq(hal_stub_pump_calls(), pumps + 1, "Music and Sample share one pump per tick");

	hal_stub_advance_ms(40);  // 882 frames -> 512 + 370
	sample.update();
	checkEq(hal_stub_pump_calls(), pumps + 3, "long ticks are chunked");
	checkEq(hal_stub_last_pump_frames(), 370, "last chunk is the remainder");

	// A clock that goes backwards re-primes instead of stalling forever.
	hal_stub_reset_time();
	music.update();
	checkEq(hal_stub_pump_calls(), pumps + 3, "clock reset re-primes without pumping");
	hal_stub_advance_ms(20);
	music.update();
	checkEq(hal_stub_last_pump_frames(), 441, "pumping resumes after a clock reset");

	// ---------------------------------------------------------------- 5
	music.play("music/c.ogg");
	music.reset();
	check(!music.isPlaying(), "reset stops music");
	checkStr(hal_stub_music_path(), "", "reset closes the HAL stream");
	music.enable(true);
	check(!music.isPlaying(), "reset forgets the remembered track");

	// reset also clears the pump clock/accumulator: the next update primes
	// again (no pump) even though the stub clock did not move.
	const int pumpsBefore = hal_stub_pump_calls();
	sample.reset();
	sample.update();
	checkEq(hal_stub_pump_calls(), pumpsBefore, "reset re-primes the pump clock");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("audio: all %d checks passed\n", g_checks);
	return 0;
}
