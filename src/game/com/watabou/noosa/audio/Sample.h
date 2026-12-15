// SPD C++17 port -- com.watabou.noosa.audio.Sample, mapped onto the HAL Audio
// group.
//
// Java: a singleton one-shot SFX player backed by libGDX/OpenAL. The port has
// hal_audio_play_sample(id, volume, pitch) (src/hal/hal.h), which returns a
// voice handle or a negative HalResult.
//
// What is NOT real: the voice mixer behind hal_audio_pump, and voice
// retirement -- the HAL has no stop/query/completion signal, so this facade
// cannot know when a sample ends. See audio_pump.h.
#pragma once

#include <vector>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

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
