// SPD C++17 port -- shared audio-pump bookkeeping for noosa::Music and
// noosa::Sample.
//
// Java's Music.update()/Sample.update() both eventually feed libGDX's OpenAL
// mixer. The HAL's mixer is a PULL model (hal_audio_pump), so both facades must
// ask for the frames owed since the last tick -- this file owns that accounting
// so running both updates in one frame still pumps exactly once.
//
// The state lives in inline functions, so every translation unit shares one
// instance (C++17 guarantees a single object for an inline function's local
// static).
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace audio_detail {

inline float& framesOwed() {
	static float value = 0.0f;
	return value;
}

inline uint64_t& lastPumpMs() {
	static uint64_t value = 0;
	return value;
}

inline bool& pumpClockValid() {
	static bool value = false;
	return value;
}

// The mixer pump. hal_audio_pump() is a PULL model: the game must ask for
// audio every frame or nothing is heard.
//
// What is real today: the PC HAL mixes voices and music (the original OGG/MP3
// via stb_vorbis/dr_mp3, or a staged WAV) into the frames pulled here, and the
// RP2350 HAL mixes voices and WAV music. What is still missing is hardware
// output on the RP2350 (no I2S/PWM DAC is wired yet), so on that board the
// pulled PCM has nowhere to go - pumping is still correct, but it must not be
// described as audible playback there.
inline void pumpAudioFrame() {
	const uint64_t now = hal_time_ms();
	if (!pumpClockValid()) {
		pumpClockValid() = true;
		lastPumpMs() = now;
		return;
	}
	if (now == lastPumpMs()) return;  // already pumped this tick
	if (now < lastPumpMs()) {         // clock reset / went backwards
		lastPumpMs() = now;
		return;
	}

	uint64_t deltaMs = now - lastPumpMs();
	lastPumpMs() = now;

	// Do not try to catch up an unbounded backlog (app suspended, debugger
	// break): more than a quarter second of audio in one tick is useless.
	if (deltaMs > 250) deltaMs = 250;

	framesOwed() += static_cast<float>(deltaMs) *
	                (static_cast<float>(HAL_AUDIO_RATE) / 1000.0f);
	int frames = static_cast<int>(framesOwed() + 0.5f);
	if (frames <= 0) return;
	framesOwed() -= static_cast<float>(frames);

	// 512 frames is ~23 ms at 22050 Hz: one normal 60 fps tick fits in a single
	// call, and longer ticks are chunked so the stack stays small on MCUs.
	int16_t buffer[512];
	while (frames > 0) {
		const int chunk = frames < 512 ? frames : 512;
		if (hal_audio_pump(buffer, chunk) < 0) {
			framesOwed() += static_cast<float>(frames);
			break;
		}
		frames -= chunk;
	}
}

inline void resetAudioPump() {
	framesOwed() = 0.0f;
	lastPumpMs() = 0;
	pumpClockValid() = false;
}

inline float clampVolume(float value) {
	if (!(value >= 0.0f)) return 0.0f;  // also clamps NaN
	if (value > 1.0f) return 1.0f;
	return value;
}

// ---- staged audio names ------------------------------------------------
//
// The Java game ships OGG music and MP3 sound effects. Two trees can serve
// them: the ORIGINAL assets, staged verbatim ("<asset root>/music/x.ogg", see
// hal/asset_io.h), and the CONVERTED WAVs that tools/convert_audio.py writes
// under the audio staging root ("<audio root>/music/x.wav"). The PC music
// stream prefers the original OGG/MP3 when it exists and falls back to the WAV,
// so these helpers mirror exactly that layout:
//
//     "sounds/click.mp3"  -> "<audio root>/sounds/click.wav"
//     "music/caves_1.ogg" -> "<audio root>/music/caves_1.wav"
//     "music/caves_1.ogg" -> "<asset root>/music/caves_1.ogg"  (original)
//
// ROOT (first match wins): $SPD_AUDIO_STAGE_DIR, then "assets/audio"
// (relative, resolved under the HAL files root like every other asset). The
// asset root mirrors hal/asset_io.h: $SPD_ASSET_STAGE_DIR, then
// "assets/generated".

inline const char* audioStageRoot() {
	const char* env = std::getenv("SPD_AUDIO_STAGE_DIR");
	if (env != nullptr && env[0] != '\0') return env;
	return "assets/audio";
}

// Root of the original (unconverted) assets - the tree holding the .ogg files.
inline const char* audioAssetRoot() {
	const char* env = std::getenv("SPD_ASSET_STAGE_DIR");
	if (env != nullptr && env[0] != '\0') return env;
	return "assets/generated";
}

// Swap a trailing ".ogg"/".mp3" for ".wav". Returns false - leaving `out`
// untouched - for a name that is already WAV or has an unknown extension.
// Lower case only: the Java asset names are lower case.
inline bool audioWavName(const char* javaRel, char* out, std::size_t cap) {
	if (javaRel == nullptr || out == nullptr || cap == 0) return false;
	const std::size_t len = std::strlen(javaRel);
	if (len < 4 || len >= cap) return false;
	const char* tail = javaRel + len - 4;
	if (std::strcmp(tail, ".ogg") != 0 && std::strcmp(tail, ".mp3") != 0) {
		return false;
	}
	std::memcpy(out, javaRel, len - 4);
	std::memcpy(out + (len - 4), ".wav", 5);  // includes the NUL
	return true;
}

// "<root>/<name with .wav>" (root empty = name alone). False on overflow or
// an unconvertible name.
inline bool stagedAudioPath(const char* javaRel, const char* root, char* out,
                            std::size_t cap) {
	if (out == nullptr || cap == 0) return false;
	char wav[512];
	if (!audioWavName(javaRel, wav, sizeof(wav))) return false;
	const bool hasRoot = root != nullptr && root[0] != '\0';
	const int n = std::snprintf(out, cap, "%s%s%s", hasRoot ? root : "",
	                           hasRoot ? "/" : "", wav);
	return n > 0 && static_cast<std::size_t>(n) < cap;
}

// stagedAudioPath() with the default/env root.
inline bool stagedAudioPath(const char* javaRel, char* out, std::size_t cap) {
	return stagedAudioPath(javaRel, audioStageRoot(), out, cap);
}

// Sample.cpp's ensureSampleBank() tries originalAudioPath() first and falls
// back to stagedAudioPath(), so one-shot SFX get the same original-asset-
// before-WAV priority as the music stream below.

// "<root>/<javaRel>" with the extension unchanged: the ORIGINAL asset the
// manifest names (an .ogg stays .ogg). False on overflow.
inline bool originalAudioPath(const char* javaRel, const char* root, char* out,
                              std::size_t cap) {
	if (javaRel == nullptr || out == nullptr || cap == 0) return false;
	const bool hasRoot = root != nullptr && root[0] != '\0';
	const int n = std::snprintf(out, cap, "%s%s%s", hasRoot ? root : "",
	                           hasRoot ? "/" : "", javaRel);
	return n > 0 && static_cast<std::size_t>(n) < cap;
}

// originalAudioPath() with the default/env asset root.
inline bool originalAudioPath(const char* javaRel, char* out, std::size_t cap) {
	return originalAudioPath(javaRel, audioAssetRoot(), out, cap);
}

}  // namespace audio_detail
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
