// SPD C++17 port -- com.watabou.noosa.audio.Music, mapped onto the HAL Audio
// group.
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/audio/Music.java
//
// Java: an enum singleton backed by libGDX/OpenAL streaming music. The port
// drives hal_audio_music_stream_open/stop (src/hal/hal.h) and keeps Java's
// whole facade state: lastPlayed, looping, the playlist (trackList/trackChances/
// trackQueue/shuffle), the fade envelope (fadeTime/fadeTotal/onFadeOut) and the
// paused flag. Pause/resume close and reopen the stream because the HAL has no
// pause.
//
// COMPLETION SIGNAL. Java's playlist advances from libGDX's
// Music.OnCompletionListener (trackLooper -> playNextTrack). The HAL reports
// the end of a non-looping stream through hal_audio_music_completed() (a
// one-shot event; the PC mixer tracks it in MusicStream, the RP2350 in
// mix_music), and noosa::Game polls it every frame and calls
// onTrackCompleted() - the listener's logic lives there and in
// playNextTrack(). The port-only CompletionProbe remains for tests and for a
// backend that owns the audio thread and wants to push instead.
//
// GAIN. Java sets player.setVolume(volumeWithFade()) on one player. The HAL
// has a per-source music gain (hal_audio_music_set_volume) plus a master gain
// shared with Sample: update() sends the FADE factor to the music source (so a
// fade does not duck samples) while volume() keeps driving the master, which
// makes the audible music level volume * fade - the same product as Java.
//
// RP2350: the music stream is RIFF/WAVE only; looping, completion and gain
// all live in src/hal/rp2350/pico_audio.cpp's mixer, but the I2S sink is a
// no-op until the pins are assigned, so nothing is audible on that board yet.
#pragma once

#include <string>
#include <vector>

#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Music {
public:
	// Port-only completion source, standing in for libGDX's
	// Music.OnCompletionListener. Returns true when the current stream has
	// ended; update() then calls onTrackCompleted(). Null (the default) means
	// update() polls nothing - noosa::Game's hal_audio_music_completed() poll
	// is the normal path, and a backend that owns the audio thread can push
	// through this probe instead.
	using CompletionProbe = bool (*)();

	static Music& instance();

	// Java: public synchronized void play( String assetName, boolean looping )
	// The path is remembered even when disabled/paused, so enable(true) and
	// resume() can open the stream later. NULL forgets it and stops.
	void play(const char* assetName, bool looping = true);

	// Java: public synchronized void playTracks( String[] tracks,
	//                                             float[] chances, boolean shuffle )
	// Plays a random track from `tracks` (each with its own play chance) and
	// queues the rest; onTrackCompleted() refills and advances it.
	void playTracks(const char* const* tracks, const float* chances, int count,
	                bool shuffle);

	// Java: public synchronized void fadeOut( float duration, Callback onComplete )
	// Fades the CURRENT envelope into a new `duration` and replaces the
	// completion callback. update() ticks it in game time.
	void fadeOut(float duration, spd::Ref<utils::Callback> onComplete);

	// Java: public synchronized void end() -- forget the track/playlist and stop.
	void end();

	// Java: public synchronized void stop()
	void stop();

	// Java: public synchronized void enable( boolean value ) / isEnabled()
	void enable(bool value);
	bool isEnabled() const;

	// Java: public synchronized void volume( float value )
	// There is only ONE master gain in the HAL, shared with Sample; the
	// per-source mix would need the mixer seam.
	void volume(float value);
	float volume() const;

	// Java: public synchronized void pause() / resume() / paused()
	// The HAL has no pause: pause() closes the stream, resume() reopens the
	// remembered path. Both are honest about the stream really being closed.
	void pause();
	void resume();
	bool paused() const;

	// Java: public synchronized boolean isPlaying()
	bool isPlaying() const;

	// Java: public synchronized void update() -- the per-frame streaming/mixer
	// tick. Also polls the CompletionProbe and ticks the fade envelope.
	void update();

	// Java: public synchronized void reset()
	void reset();

	// Port-only: what Java's trackLooper.onCompletion does -- advance only when
	// no fade is in progress (fadeTotal == -1), exactly like Music.java:190.
	// Called by update() when the completion probe fires, or directly by a
	// backend that owns the audio thread.
	void onTrackCompleted();

	// Port-only: the envelope Java applies to the music player's volume
	// (volume * fade factor), and the fade factor alone - what the HAL's
	// per-source music gain receives (see the header notes).
	float volumeWithFade() const;
	float fadeGain() const;

	// Port-only: install/clear the completion source (see CompletionProbe).
	static void setCompletionProbe(CompletionProbe probe);

	// Port-only: state Java keeps private, for tests and for the eventual HAL
	// wiring.
	const std::string& currentTrack() const { return path_; }
	bool hasTrackList() const { return !trackList_.empty(); }
	int trackQueueSize() const { return static_cast<int>(trackQueue_.size()); }
	int trackCount() const { return static_cast<int>(trackList_.size()); }
	bool shuffle() const { return shuffle_; }

private:
	Music() = default;

	// Java: private synchronized void play( String track,
	//                                        Music.OnCompletionListener listener )
	// `loopToNext` == listener == trackLooper.
	void playTrack(const std::string& track, bool loopToNext);
	// Java: private synchronized void playNextTrack( Music music )
	void playNextTrack();
	// Java: playTracks' body, taking owned copies so enable(true) can replay
	// the remembered list without reset() clearing it under itself.
	void playTracksInternal(const std::vector<std::string>& tracks,
	                        const std::vector<float>& chances, bool shuffle);
	// Open `path_` on the HAL (if allowed) and update playing_/hasPlayer_.
	bool openStream();

	// Java: private com.badlogic.gdx.audio.Music player;
	// libGDX keeps a player object while paused; the port's stream exists only
	// while it is really playing, so hasPlayer_ is the closest equivalent and
	// resumePending_ remembers a stream closed by pause().
	bool hasPlayer_ = false;

	// Java: private String lastPlayed; (path_ is both lastPlayed and the
	// currently requested track)
	std::string path_;
	// Java: private boolean looping;
	bool looping_ = true;

	// Java: private boolean enabled = true; private float volume = 1f;
	bool enabled_ = true;
	float volume_ = 1.0f;

	// Java: private float fadeTime = -1f; private float fadeTotal = -1f;
	float fadeTime_ = -1.0f;
	float fadeTotal_ = -1.0f;
	// Java: private Callback onFadeOut = null;
	spd::Ref<utils::Callback> onFadeOut_;

	// Java: String[] trackList; float[] trackChances;
	std::vector<std::string> trackList_;
	std::vector<float> trackChances_;
	// Java: private final ArrayList<String> trackQueue = new ArrayList<>();
	std::vector<std::string> trackQueue_;
	// Java: boolean shuffle = false;
	bool shuffle_ = false;

	// Java: private boolean paused = false;
	bool paused_ = false;
	// Java: the player's playing state (player != null && player.isPlaying()).
	bool playing_ = false;
	bool resumePending_ = false;

	// Port-only: true while the current track was started by the playlist, so
	// a completion advances it (Java's listener identity check).
	bool trackLooper_ = false;

	// Port-only: the installed completion source (shared by the singleton).
	static CompletionProbe completionProbe_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
