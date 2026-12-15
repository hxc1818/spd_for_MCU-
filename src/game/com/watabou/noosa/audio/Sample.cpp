// SPD C++17 port -- com.watabou.noosa.audio.Sample. See Sample.h.
#include "game/com/watabou/noosa/audio/Sample.h"

#include <cstddef>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/audio_pump.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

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
	volume_ = audio_detail::clampVolume(value);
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
	// seam; pretending to track it here would be a lie.
	audio_detail::pumpAudioFrame();
}

void Sample::reset() {
	delayed_.clear();
	audio_detail::resetAudioPump();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
