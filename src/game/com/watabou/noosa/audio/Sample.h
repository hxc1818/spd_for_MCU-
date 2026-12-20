// SPD C++17 port -- com.watabou.noosa.audio.Sample, mapped onto the HAL Audio
// group.
//
// Java: a singleton one-shot SFX player backed by libGDX/OpenAL. The port has
// hal_audio_play_sample(id, volume, pitch) (src/hal/hal.h), which returns a
// voice handle or a negative HalResult.
//
// SAMPLE IDS: Java keys sounds by asset path string (Assets.Sounds.HIT). The
// HAL keys its bank by small ints, so the port uses the index of the path in
// Assets.Sounds.all - idFor(path) - and the bank is registered under exactly
// those ids at boot.
//
// What is NOT real: voice retirement. Java's Sample owns the Sound objects
// and the HAL owns a fixed HAL_AUDIO_MAX_VOICES pool instead; its mixer
// retires a voice when the sample's PCM ends (stealing the oldest when the
// pool is full), and there is no per-voice stop/query/completion signal. So
// play() can only hand back the voice handle it got; the facade can never
// observe a voice again. load() is ported (Java's explicit preload), and
// pause()/resume()/unload() are ported to what the HAL can express: the HAL
// pauses the whole voice pool (no per-instance handles) and can drop a sample
// by id. What stays a gap: per-Sound disposal with arena reclamation on the
// RP2350, per-instance pause semantics, and panning (the HAL is mono). See
// audio_pump.h and the notes on each method.
#pragma once

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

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
	// `id` is the index in Assets.Sounds.all. Returns the HAL voice handle,
	// or -1 when disabled / not played.
	int play(int id, float volume = 1.0f, float pitch = 1.0f);

	// Port convenience for call sites that still hold the Java asset path:
	// resolves it through idFor() and falls back to -1 for unknown paths.
	int play(const char* asset, float volume = 1.0f, float pitch = 1.0f);

	// The HAL sample id of a Java sound path ("sounds/hit.mp3"), or -1 when it
	// is not part of Assets.Sounds.all. Header-inline so callers (and tests)
	// can use the mapping without linking the player.
	static int idFor(const char* asset) {
		if (asset == nullptr) return -1;
		int count = 0;
		const char* const* all =
		    spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets::
		        Sounds::all(&count);
		for (int i = 0; i < count; ++i) {
			if (std::strcmp(all[i], asset) == 0) return i;
		}
		return -1;
	}

	// Java: public synchronized void load( final String asset )
	// Loads one sound into the HAL sample bank now instead of lazily on first
	// play (the original asset first, then the converted WAV, like the boot
	// bank). Returns HAL_OK or a negative HalResult; an unknown asset is -1.
	int load(const char* asset);

	// Java: public synchronized void unload( Object src )
	// Drops the sound registered under `asset` (HAL id = Sounds.all index).
	// Unknown assets are a no-op, like Java's ids.containsKey check. On the
	// RP2350 the bounded arena is not reclaimed - the id just goes silent.
	void unload(const char* asset);

	// Java: public synchronized void pause() / resume()
	// The HAL has no per-voice handles, so this freezes/continues the WHOLE
	// one-shot voice pool; music is a separate source and keeps playing.
	void pause();
	void resume();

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
