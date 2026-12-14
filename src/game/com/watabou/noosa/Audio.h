// SPD C++17 port -- noosa audio facade, mapped onto the HAL Audio group.
//
// Java: com.watabou.noosa.audio.Music and .Sample are singletons backed by
// libGDX/OpenAL. The port has hal_audio_* (src/hal/hal.h): one-shot samples by
// id, a streaming music file, and a PULL-model mixer pump.
//
// What is real here: play()/stop() forward to the HAL.
// What is NOT: the mixer that would pull hal_audio_pump() every frame and mix
// the music stream with active voices. update() is therefore a LOUD STUB: it
// warns once on stderr instead of pretending audio is complete.
#pragma once

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Music {
public:
	static Music& instance();

	// Java: public void play( String assetName )
	void play(const char* path);
	// Java: public void stop()
	void stop();

	// Java: public void update() -- the streaming/mixer tick.
	void update();

	// Java: public void reset()
	void reset();

private:
	Music() = default;
	bool warned_ = false;
};

class Sample {
public:
	static Sample& instance();

	// Java: public int play( int id ) / play( int id, float volume, float pitch )
	int play(int id, float volume = 1.0f, float pitch = 1.0f);

	// Java: public void update()
	void update();

	// Java: public void reset()
	void reset();

private:
	Sample() = default;
	bool warned_ = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
