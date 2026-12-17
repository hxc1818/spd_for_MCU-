// SPD C++17 port -- com.watabou.noosa.audio.Music. See Music.h.
#include "game/com/watabou/noosa/audio/Music.h"

#include "game/com/watabou/noosa/audio/audio_pump.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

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
	// `path` is the Java asset name ("music/caves_1.ogg"). Resolution belongs
	// to the HAL: the PC backend decodes the original OGG or MP3 first and only
	// then falls back to the WAV staged by tools/convert_audio.py (see
	// audio_pump.h / src/hal/pc_sdl2/audio_mix.h).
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
	volume_ = audio_detail::clampVolume(value);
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
	audio_detail::pumpAudioFrame();
}

void Music::reset() {
	stop();
	path_.clear();
	audio_detail::resetAudioPump();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
