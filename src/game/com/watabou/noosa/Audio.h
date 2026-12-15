// SPD C++17 port -- noosa audio facade, mapped onto the HAL Audio group.
//
// Java: com.watabou.noosa.audio.Music and .Sample are singletons backed by
// libGDX/OpenAL. The port has hal_audio_* (src/hal/hal.h): one-shot samples by
// id, a streaming music file, and a PULL-model mono mixer pump.
//
// What is real here:
//   - enable/volume map onto the HAL master switch and gain.
//   - music play/stop/pause/resume map onto music_stream_open/music_stop, with
//     the requested path remembered so pause/resume can reopen the stream.
//   - update() pumps the HAL queue once per real-time tick (hal_audio_pump),
//     sized from the clock, and fires delayed samples.
// What is NOT real: the SDL audio device, the music decoder and the voice
// mixer behind hal_audio_pump. See the seam comment in Audio.cpp.
#pragma once

#include <string>
#include <vector>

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
	// The path is remembered even when disabled/paused, so enable(true) and
	// resume() can open the stream later. NULL forgets it and stops.
	void play(const char* path);
	// Java: public void stop()
	void stop();

	// Java: public void enable( boolean value ) / isEnabled()
	void enable(bool value);
	bool isEnabled() const;

	// Java: public void volume( float value )
	// There is only ONE master gain in the HAL, shared with Sample; the
	// per-source mix would need the mixer seam.
	void volume(float value);
	float volume() const;

	// Java: pause() / resume() / paused()
	// The HAL has no pause: pause() closes the stream, resume() reopens the
	// remembered path. Both are honest about the stream really being closed.
	void pause();
	void resume();
	bool paused() const;

	// Java: public boolean isPlaying()
	bool isPlaying() const;

	// Java: public void update() -- the per-frame streaming/mixer tick.
	void update();

	// Java: public void reset()
	void reset();

private:
	Music() = default;
	bool enabled_ = true;
	float volume_ = 1.0f;
	bool paused_ = false;
	bool playing_ = false;
	bool resumePending_ = false;
	std::string path_;
};

class Sample {
public:
	struct Delayed {
		int id;
		float delay;
		float volume;
		float pitch;
	};

	static Sample& instance();

	// Java: public int play( int id ) / play( int id, float volume, float pitch )
	// Returns the HAL voice handle, or -1 when disabled / not played.
	int play(int id, float volume = 1.0f, float pitch = 1.0f);

	// Java: playDelayed( id, delay[, volume[, pitch]] ). Fired from update()
	// once `delay` seconds of game time have elapsed.
	void playDelayed(int id, float delay, float volume = 1.0f, float pitch = 1.0f);

	// Java: public void enable( boolean value ) / isEnabled()
	void enable(bool value);
	bool isEnabled() const;

	// Java: public void volume( float value )
	void volume(float value);
	float volume() const;

	// Java: public void update() -- drains delayed SFX, then pumps the queue.
	void update();

	// Java: public void reset()
	void reset();

private:
	Sample() = default;
	bool enabled_ = true;
	float volume_ = 1.0f;
	std::vector<Delayed> delayed_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
