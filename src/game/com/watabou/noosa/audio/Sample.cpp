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

namespace {

// Java loads Assets.Sounds.all into Sample at boot; the port has no boot hook
// of its own here, so the first play registers the bank once. Each id is the
// Sounds.all index. The ORIGINAL asset (an MP3/OGG under audioAssetRoot()) is
// tried first, matching MusicStream's original-over-converted order; the WAV
// staged by tools/convert_audio.py under audioStageRoot() is the fallback (and
// the only path the RP2350 HAL can decode today). A missing file simply leaves
// that id silent.
bool g_bankRequested = false;

void ensureSampleBank() {
	if (g_bankRequested) return;
	g_bankRequested = true;
	int count = 0;
	const char* const* all =
	    spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets::Sounds::
	        all(&count);
	char original[512];
	char staged[512];
	for (int i = 0; i < count; ++i) {
		if (audio_detail::originalAudioPath(all[i], original,
		                                    sizeof(original)) &&
		    hal_audio_load_sample(i, original) == HAL_OK) {
			continue;
		}
		if (!audio_detail::stagedAudioPath(all[i], staged, sizeof(staged))) {
			continue;
		}
		hal_audio_load_sample(i, staged);
	}
}

}  // namespace

Sample& Sample::instance() {
	static Sample sample;
	return sample;
}

int Sample::play(int id, float volume, float pitch) {
	if (!enabled_ || id < 0) return -1;
	ensureSampleBank();
	const int handle = static_cast<int>(hal_audio_play_sample(id, volume, pitch));
	// The HAL may also refuse (muted master, unknown id, no voice): Java's
	// caller only expects a handle or -1, so collapse every failure to -1.
	return handle >= 0 ? handle : -1;
}

int Sample::play(const char* asset, float volume, float pitch) {
	return play(idFor(asset), volume, pitch);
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
