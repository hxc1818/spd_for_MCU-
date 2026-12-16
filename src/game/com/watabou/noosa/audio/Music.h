// SPD C++17 port -- com.watabou.noosa.audio.Music, mapped onto the HAL Audio
// group.
//
// Java: a singleton backed by libGDX/OpenAL streaming music. The port has
// hal_audio_music_stream_open/stop (src/hal/hal.h), with the requested path
// remembered so pause/resume can reopen the stream (the HAL has no pause).
//
// What is NOT real: the music decoder behind hal_audio_pump. See audio_pump.h.
#pragma once

#include <string>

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

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
