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

int loadSampleAsset(int id, const char* asset) {
	char original[512];
	if (audio_detail::originalAudioPath(asset, original, sizeof(original)) &&
	    hal_audio_load_sample(id, original) == HAL_OK) {
		return HAL_OK;
	}
	char staged[512];
	if (!audio_detail::stagedAudioPath(asset, staged, sizeof(staged))) {
		return HAL_ERR_NOENT;
	}
	return hal_audio_load_sample(id, staged);
}

void ensureSampleBank() {
	if (g_bankRequested) return;
	g_bankRequested = true;
	int count = 0;
	const char* const* all =
	    spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets::Sounds::
	        all(&count);
	for (int i = 0; i < count; ++i) {
		loadSampleAsset(i, all[i]);
	}
}

}  // namespace

Sample& Sample::instance() {
	static Sample sample;
	return sample;
}

int Sample::load(const char* asset) {
	// Java: ids.put( asset, Gdx.audio.newSound( asset ) ) -- one sound by name.
	const int id = idFor(asset);
	if (id < 0) return -1;
	return loadSampleAsset(id, asset);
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

void Sample::unload(const char* asset) {
	// Java: if (ids.containsKey(src)) { ids.get(src).dispose(); ids.remove(src); }
	// An unknown asset is not in the bank, so there is nothing to do.
	const int id = idFor(asset);
	if (id >= 0) hal_audio_unload_sample(id);
}

void Sample::pause() {
	// Java pauses every Sound instance. The HAL has one voice pool, so this
	// freezes all one-shot voices (including ones started afterwards - the
	// documented simplification of libGDX's per-instance pause).
	hal_audio_pause_samples(1);
}

void Sample::resume() {
	hal_audio_pause_samples(0);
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

	// Voice retirement is the backend's job, not the facade's: the HAL mixer
	// retires a one-shot voice when its PCM ends (and steals the oldest beyond
	// HAL_AUDIO_MAX_VOICES), and there is no stop/query/completion call the
	// facade could use to second-guess that. Java's Sample never tracks voice
	// ids either - it only disposes whole Sound objects, which the HAL cannot
	// unload - so nothing is tracked here.
	audio_detail::pumpAudioFrame();
}

void Sample::reset() {
	delayed_.clear();
	// Java disposes every Sound in ids. The HAL bank is global and owned by
	// this facade, so drop every id; the next play() re-registers the bank.
	// (RP2350 unload only clears the ids - the arena is not reclaimed.)
	for (int id = 0; id < HAL_AUDIO_MAX_SAMPLES; ++id) {
		hal_audio_unload_sample(id);
	}
	g_bankRequested = false;
	audio_detail::resetAudioPump();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
