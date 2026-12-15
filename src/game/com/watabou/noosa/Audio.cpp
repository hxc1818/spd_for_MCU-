// SPD C++17 port -- noosa audio facade. See Audio.h.
#include "game/com/watabou/noosa/Audio.h"

#include <cstdint>
#include <cstddef>

#include "game/com/watabou/noosa/Game.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

// Frames of mono audio owed to the HAL, carried between ticks so rounding to
// whole frames does not drift.
float g_framesOwed = 0.0f;
// Wall-clock time of the last pump, in HAL milliseconds.
uint64_t g_lastPumpMs = 0;
bool g_pumpClockValid = false;

// The mixer pump. hal_audio_pump() is a PULL model: the game must ask for
// audio every frame or nothing is heard. Music::update() and Sample::update()
// both run in one frame, so the clock guard makes this pump exactly once.
//
// THE MISSING SEAM: the HAL backends currently return silence from
// hal_audio_pump() -- there is no SDL audio device, no music decoder and no
// voice mixer behind it. Pumping is still the honest thing to do (it keeps the
// queue drained and the accounting correct), but it must NOT be described as
// audible playback until that seam exists.
void pumpAudioFrame() {
	const uint64_t now = hal_time_ms();
	if (!g_pumpClockValid) {
		g_pumpClockValid = true;
		g_lastPumpMs = now;
		return;
	}
	if (now == g_lastPumpMs) return;  // already pumped this tick
	if (now < g_lastPumpMs) {         // clock reset / went backwards
		g_lastPumpMs = now;
		return;
	}

	uint64_t deltaMs = now - g_lastPumpMs;
	g_lastPumpMs = now;

	// Do not try to catch up an unbounded backlog (app suspended, debugger
	// break): more than a quarter second of audio in one tick is useless.
	if (deltaMs > 250) deltaMs = 250;

	g_framesOwed += static_cast<float>(deltaMs) *
	                (static_cast<float>(HAL_AUDIO_RATE) / 1000.0f);
	int frames = static_cast<int>(g_framesOwed + 0.5f);
	if (frames <= 0) return;
	g_framesOwed -= static_cast<float>(frames);

	// 512 frames is ~23 ms at 22050 Hz: one normal 60 fps tick fits in a single
	// call, and longer ticks are chunked so the stack stays small on MCUs.
	int16_t buffer[512];
	while (frames > 0) {
		const int chunk = frames < 512 ? frames : 512;
		if (hal_audio_pump(buffer, chunk) < 0) {
			g_framesOwed += static_cast<float>(frames);
			break;
		}
		frames -= chunk;
	}
}

void resetAudioPump() {
	g_framesOwed = 0.0f;
	g_lastPumpMs = 0;
	g_pumpClockValid = false;
}

float clampVolume(float value) {
	if (!(value >= 0.0f)) return 0.0f;  // also clamps NaN
	if (value > 1.0f) return 1.0f;
	return value;
}

}  // namespace

Music& Music::instance() {
	static Music music;
	return music;
}

void Music::play(const char* path) {
	if (!path) {
		path_.clear();
		stop();
		return;
	}
	path_ = path;
	resumePending_ = false;
	if (!enabled_ || paused_) {
		// Java remembers lastPlayed and defers opening until enabled/resumed.
		if (playing_) {
			hal_audio_music_stop();
			playing_ = false;
		}
		return;
	}
	playing_ = hal_audio_music_stream_open(path_.c_str()) == HAL_OK;
}

void Music::stop() {
	playing_ = false;
	paused_ = false;
	resumePending_ = false;
	hal_audio_music_stop();
}

void Music::enable(bool value) {
	enabled_ = value;
	// One HAL master switch is shared with Sample: the last facade to touch it
	// wins. Per-source gating stays in each facade (play() checks enabled_).
	hal_audio_set_enabled(value ? 1 : 0);
	if (!value) {
		if (playing_) {
			hal_audio_music_stop();
			playing_ = false;
		}
		return;
	}
	// Java enable(true) replays whatever was last requested.
	if (!paused_ && !playing_ && !path_.empty()) {
		playing_ = hal_audio_music_stream_open(path_.c_str()) == HAL_OK;
	}
}

bool Music::isEnabled() const {
	return enabled_;
}

void Music::volume(float value) {
	volume_ = clampVolume(value);
	hal_audio_set_volume(volume_);
}

float Music::volume() const {
	return volume_;
}

void Music::pause() {
	if (paused_) return;
	paused_ = true;
	resumePending_ = playing_;
	if (playing_) {
		// No pause in the HAL: close the stream and remember to reopen it.
		hal_audio_music_stop();
		playing_ = false;
	}
}

void Music::resume() {
	if (!paused_) return;
	paused_ = false;
	if (resumePending_ && enabled_ && !playing_ && !path_.empty()) {
		playing_ = hal_audio_music_stream_open(path_.c_str()) == HAL_OK;
	}
	resumePending_ = false;
}

bool Music::paused() const {
	return paused_;
}

bool Music::isPlaying() const {
	return playing_ && !paused_;
}

void Music::update() {
	pumpAudioFrame();
}

void Music::reset() {
	stop();
	path_.clear();
	resetAudioPump();
}

Sample& Sample::instance() {
	static Sample sample;
	return sample;
}

int Sample::play(int id, float volume, float pitch) {
	if (!enabled_) return -1;
	const int handle = static_cast<int>(hal_audio_play_sample(id, volume, pitch));
	// The HAL may also refuse (muted master, bad id, no voice): Java's caller
	// only expects a handle or -1, so collapse every failure to -1.
	return handle >= 0 ? handle : -1;
}

void Sample::playDelayed(int id, float delay, float volume, float pitch) {
	if (delay <= 0.0f) {
		play(id, volume, pitch);
		return;
	}
	// Queued even when disabled: Java decides at fire time, so toggling
	// enable() in between behaves the same.
	Delayed delayed;
	delayed.id = id;
	delayed.delay = delay;
	delayed.volume = volume;
	delayed.pitch = pitch;
	delayed_.push_back(delayed);
}

void Sample::enable(bool value) {
	enabled_ = value;
	hal_audio_set_enabled(value ? 1 : 0);
}

bool Sample::isEnabled() const {
	return enabled_;
}

void Sample::volume(float value) {
	volume_ = clampVolume(value);
	hal_audio_set_volume(volume_);
}

float Sample::volume() const {
	return volume_;
}

void Sample::update() {
	// Delayed SFX, as in Java Sample.update(): count down in game time.
	const float elapsed = Game::elapsed;
	for (std::size_t i = 0; i < delayed_.size();) {
		delayed_[i].delay -= elapsed;
		if (delayed_[i].delay <= 0.0f) {
			play(delayed_[i].id, delayed_[i].volume, delayed_[i].pitch);
			delayed_[i] = delayed_.back();
			delayed_.pop_back();
		} else {
			++i;
		}
	}

	// One-shot voices cannot be tracked: hal_audio_play_sample() returns a
	// handle but the HAL has no stop/query/completion signal, so the facade
	// cannot know when a sample ends. Voice retirement belongs to the mixer
	// seam above; pretending to track it here would be a lie.
	pumpAudioFrame();
}

void Sample::reset() {
	delayed_.clear();
	resetAudioPump();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
