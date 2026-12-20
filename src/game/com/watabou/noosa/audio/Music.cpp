// SPD C++17 port -- com.watabou.noosa.audio.Music. See Music.h.
#include "game/com/watabou/noosa/audio/Music.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/audio_pump.h"
#include "game/com/watabou/utils/Random.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Music::CompletionProbe Music::completionProbe_ = nullptr;

Music& Music::instance() {
	static Music music;
	return music;
}

void Music::setCompletionProbe(CompletionProbe probe) {
	completionProbe_ = probe;
}

bool Music::openStream() {
	if (path_.empty()) return false;
	// `path_` is the Java asset name ("music/caves_1.ogg"). Resolution belongs
	// to the HAL: the PC backend decodes the original OGG or MP3 first and only
	// then falls back to the WAV staged by tools/convert_audio.py (see
	// audio_pump.h / src/hal/pc_sdl2/audio_mix.h).
	const bool ok = hal_audio_music_stream_open(path_.c_str()) == HAL_OK;
	if (ok) {
		// Java: player.setLooping(looping) right after createPlayer(), then
		// player.setVolume(volumeWithFade()).
		hal_audio_music_set_looping(looping_ ? 1 : 0);
		hal_audio_music_set_volume(fadeGain());
	}
	playing_ = ok;
	hasPlayer_ = ok;
	return ok;
}

void Music::play(const char* assetName, bool looping) {
	// Java: if (player != null && lastPlayed != null &&
	//             lastPlayed.equals(assetName)) { setVolume; if (!isPlaying)
	//             player.play(); return; }
	if (hasPlayer_ && !path_.empty() && assetName != nullptr &&
	    path_ == assetName) {
		// Java: player.setVolume(volumeWithFade()); if (!isPlaying) play().
		hal_audio_music_set_volume(fadeGain());
		if (!playing_ && !paused_ && enabled_) openStream();
		return;
	}

	// Copy before reset(): reset() forgets path_, and enable(true) calls
	// play( path_.c_str(), ... ) -- Java's lastPlayed is a separate String
	// that reset() never clears, so the argument must not alias path_.
	const std::string requested = assetName != nullptr ? assetName : "";

	reset();

	// Java: lastPlayed = assetName; trackList = null; this.looping = looping;
	//       this.shuffle = false;
	path_ = requested;
	looping_ = looping;
	shuffle_ = false;

	if (!enabled_ || assetName == nullptr) return;

	// Java: play(assetName, null)
	playTrack(path_, false);
}

void Music::playTracks(const char* const* tracks, const float* chances,
                       int count, bool shuffle) {
	// Java: if (tracks == null || tracks.length == 0 ||
	//             tracks.length != chances.length) { stop(); return; }
	if (tracks == nullptr || chances == nullptr || count <= 0) {
		stop();
		return;
	}
	std::vector<std::string> list;
	std::vector<float> probs;
	list.reserve(static_cast<std::size_t>(count));
	probs.reserve(static_cast<std::size_t>(count));
	for (int i = 0; i < count; ++i) {
		list.emplace_back(tracks[i] != nullptr ? tracks[i] : "");
		probs.push_back(chances[i]);
	}
	playTracksInternal(list, probs, shuffle);
}

void Music::playTracksInternal(const std::vector<std::string>& tracks,
                               const std::vector<float>& chances,
                               bool shuffle) {
	// Java: lists are considered the same if they are identical or merely
	// shifted, e.g. the regular title theme and the victory theme.
	if (hasPlayer_ && !trackList_.empty() &&
	    tracks.size() == trackList_.size()) {
		bool sameList = false;
		const int n = static_cast<int>(tracks.size());
		for (int ofs = 0; ofs < n && !sameList; ++ofs) {
			sameList = true;
			for (int j = 0; j < n; ++j) {
				const int i = (j + ofs) % n;
				if (tracks[static_cast<std::size_t>(i)] !=
				        trackList_[static_cast<std::size_t>(j)] ||
				    chances[static_cast<std::size_t>(i)] !=
				        trackChances_[static_cast<std::size_t>(j)]) {
					sameList = false;
					break;
				}
			}
		}
		if (sameList) {
			// Java: player.setVolume(volumeWithFade()); if (!isPlaying) play().
			hal_audio_music_set_volume(fadeGain());
			if (!playing_ && !paused_ && enabled_) openStream();
			return;
		}
	}

	reset();

	// Java: lastPlayed = null; trackList = tracks; trackChances = chances;
	//       trackQueue.clear();
	path_.clear();
	trackList_ = tracks;
	trackChances_ = chances;
	trackQueue_.clear();

	// Java creates every player up front (to cache it) and rolls each
	// track's chance. The HAL opens one stream at a time, so "caching" is
	// the no-op here; the Random draw must stay for every track, in order.
	for (std::size_t i = 0; i < trackList_.size(); ++i) {
		if (utils::Random::Float() < trackChances_[i]) {
			trackQueue_.push_back(trackList_[i]);
		}
	}

	// Java: this.looping = false; this.shuffle = shuffle;
	looping_ = false;
	shuffle_ = shuffle;

	if (!enabled_ || trackQueue_.empty()) return;

	// Java: play(trackQueue.remove(0), trackLooper)
	const std::string first = trackQueue_.front();
	trackQueue_.erase(trackQueue_.begin());
	playTrack(first, true);
}

void Music::playTrack(const std::string& track, bool loopToNext) {
	// Java: fadeTime = fadeTotal = -1; player = createPlayer(track);
	//       player.setLooping(looping); player.setVolume(volumeWithFade());
	//       if (!paused) player.play(); set the listener.
	fadeTime_ = -1.0f;
	fadeTotal_ = -1.0f;
	path_ = track;
	trackLooper_ = loopToNext;
	playing_ = false;
	hasPlayer_ = false;

	if (paused_) {
		// Java still creates the player while paused and only skips play().
		// Opening the HAL stream would start sound, so it is deferred to
		// resume() instead.
		resumePending_ = true;
		hasPlayer_ = true;
		return;
	}
	openStream();
}

void Music::onTrackCompleted() {
	// Java trackLooper.onCompletion: don't play the next track while a fade
	// is in progress.
	if (fadeTotal_ == -1.0f) playNextTrack();
}

void Music::playNextTrack() {
	// Java: if (trackList == null || trackList.length == 0 ||
	//             music != player || player.isLooping()) return;
	if (trackList_.empty() || !trackLooper_ || looping_) return;

	stop();

	if (trackQueue_.empty()) {
		for (std::size_t i = 0; i < trackList_.size(); ++i) {
			if (utils::Random::Float() < trackChances_[i]) {
				trackQueue_.push_back(trackList_[i]);
			}
		}
		// Java: Collections.shuffle(trackQueue) -- deterministic here, using
		// the port's Random (same Fisher-Yates as java.util.Collections).
		if (shuffle_) utils::Random::shuffle(trackQueue_);
	}

	if (!enabled_ || trackQueue_.empty()) return;

	const std::string next = trackQueue_.front();
	trackQueue_.erase(trackQueue_.begin());
	playTrack(next, true);
}

void Music::fadeOut(float duration, spd::Ref<utils::Callback> onComplete) {
	// Java: if (fadeTotal == -1f) { fadeTotal = duration; fadeTime = 0; }
	//       else { fadeTime = (fadeTime/fadeTotal)*duration; fadeTotal = duration; }
	//       onFadeOut = onComplete;
	if (fadeTotal_ == -1.0f) {
		fadeTotal_ = duration;
		fadeTime_ = 0.0f;
	} else {
		fadeTime_ = (fadeTime_ / fadeTotal_) * duration;
		fadeTotal_ = duration;
	}
	onFadeOut_ = std::move(onComplete);
}

float Music::fadeGain() const {
	// The fade half of Java's volumeWithFade(): 1 with no fade in progress.
	if (fadeTotal_ > 0.0f) {
		const float value = (fadeTotal_ - fadeTime_) / fadeTotal_;
		return value > 0.0f ? value : 0.0f;
	}
	return 1.0f;
}

float Music::volumeWithFade() const {
	// Java: if (fadeTotal > 0) return Math.max(0, volume * ((fadeTotal -
	//       fadeTime) / fadeTotal)); else return volume;
	return volume_ * fadeGain();
}

void Music::update() {
	// Port-only completion poll (Java gets this from the audio thread).
	if (completionProbe_ != nullptr && completionProbe_()) {
		onTrackCompleted();
	}

	// Java: if (fadeTotal > 0 && !paused) { fadeTime += Game.elapsed;
	//           if (player != null) player.setVolume(volumeWithFade());
	//           if (fadeTime >= fadeTotal) { ... onFadeOut.call(); } }
	if (fadeTotal_ > 0.0f && !paused_) {
		fadeTime_ += Game::elapsed;
		// Java: player.setVolume(volumeWithFade()). The volume half already
		// drives the master gain (volume()); the fade half goes to the HAL's
		// per-source music gain so it does not duck Sample's voices.
		hal_audio_music_set_volume(fadeGain());
		if (fadeTime_ >= fadeTotal_) {
			fadeTime_ = -1.0f;
			fadeTotal_ = -1.0f;
			spd::Ref<utils::Callback> callback = onFadeOut_;
			onFadeOut_.reset();
			if (callback) callback->call();
		}
	}

	audio_detail::pumpAudioFrame();
}

void Music::stop() {
	// Java: if (player != null) { player.stop(); player = null; }
	playing_ = false;
	hasPlayer_ = false;
	resumePending_ = false;
	trackLooper_ = false;
	paused_ = false;
	hal_audio_music_stop();
}

void Music::end() {
	// Java: lastPlayed = null; trackList = null; stop();
	path_.clear();
	trackList_.clear();
	trackChances_.clear();
	trackQueue_.clear();
	stop();
}

void Music::enable(bool value) {
	enabled_ = value;
	// One HAL master switch is shared with Sample: the last facade to touch it
	// wins. Per-source gating stays in each facade (play() checks enabled_).
	hal_audio_set_enabled(value ? 1 : 0);

	// Java: if (isPlaying() && !value) stop();
	//       else if (!isPlaying() && value) {
	//           if (trackList != null) playTracks(...);
	//           else if (lastPlayed != null) play(lastPlayed, looping); }
	if (playing_ && !value) {
		stop();
		return;
	}
	if (!playing_ && value) {
		if (!trackList_.empty()) {
			// Copy first: reset() inside playTracks clears the members.
			const std::vector<std::string> list = trackList_;
			const std::vector<float> chances = trackChances_;
			playTracksInternal(list, chances, shuffle_);
		} else if (!path_.empty()) {
			play(path_.c_str(), looping_);
		}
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
	// Java keeps the player object; the port's stream must close, so remember
	// whether resume() should reopen it.
	resumePending_ = hasPlayer_;
	if (playing_) {
		hal_audio_music_stop();
		playing_ = false;
	}
}

void Music::resume() {
	if (!paused_) return;
	paused_ = false;
	if (resumePending_ && enabled_ && !playing_ && !path_.empty()) {
		openStream();
	}
	resumePending_ = false;
}

bool Music::paused() const {
	return paused_;
}

bool Music::isPlaying() const {
	return playing_ && !paused_;
}

void Music::reset() {
	// Java: stop the player and dispose every cached track player. The port's
	// stream is the only player, and the remembered track/playlist are the
	// "cache" the next play()/playTracks() replaces, so they are dropped too.
	stop();
	path_.clear();
	trackList_.clear();
	trackChances_.clear();
	trackQueue_.clear();
	shuffle_ = false;
	looping_ = true;
	fadeTime_ = -1.0f;
	fadeTotal_ = -1.0f;
	onFadeOut_.reset();
	audio_detail::resetAudioPump();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
