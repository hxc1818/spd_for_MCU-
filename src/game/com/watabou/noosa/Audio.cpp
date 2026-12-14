// SPD C++17 port -- noosa audio facade. See Audio.h.
#include "game/com/watabou/noosa/Audio.h"

#include <cstdio>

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
	hal_audio_music_stream_open(path);
}

void Music::stop() {
	hal_audio_music_stop();
}

void Music::update() {
	if (!warned_) {
		warned_ = true;
		// LOUD on purpose: the stream is opened in the HAL, but nothing pulls
		// hal_audio_pump() yet, so no music is actually audible.
		std::fprintf(stderr,
		             "[noosa] STUB: Music::update() - mixer/pump not implemented; "
		             "music stream is opened but never mixed\n");
	}
}

void Music::reset() {
	stop();
}

Sample& Sample::instance() {
	static Sample sample;
	return sample;
}

int Sample::play(int id, float volume, float pitch) {
	return static_cast<int>(hal_audio_play_sample(id, volume, pitch));
}

void Sample::update() {
	if (!warned_) {
		warned_ = true;
		std::fprintf(stderr,
		             "[noosa] STUB: Sample::update() - voice mixer not implemented; "
		             "one-shot samples are forwarded to the HAL only\n");
	}
}

void Sample::reset() {
	// Nothing is retained in the stub.
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
