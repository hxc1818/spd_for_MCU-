// SPD C++17 port -- com.watabou.noosa.MovieClip. See MovieClip.h.
#include "game/com/watabou/noosa/MovieClip.h"

#include <cmath>

#include "compat/java_math.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

MovieClip::Animation::Animation(int fps, bool looped)
    : delay(1.0f / static_cast<float>(fps)), looped(looped) {}

MovieClip::Animation& MovieClip::Animation::setFrames(
    const std::vector<utils::RectF>& newFrames) {
	frames = newFrames;
	return *this;
}

MovieClip::Animation& MovieClip::Animation::setFrames(
    const TextureFilm& film, std::initializer_list<int> frameIds) {
	// Java:
	//   this.frames = new RectF[frames.length];
	//   for (int i=0; i < frames.length; i++) this.frames[i] = film.get(frames[i]);
	frames.clear();
	frames.reserve(frameIds.size());
	for (const int id : frameIds) {
		const utils::RectF* frameRect = film.get(id);
		// Java stores null and NPEs on the next play(); assert at the source.
		SPD_ASSERT(frameRect != nullptr,
		           "Animation::setFrames: film has no such frame id");
		if (frameRect != nullptr) {
			frames.push_back(*frameRect);
		}
	}
	return *this;
}

MovieClip::Animation MovieClip::Animation::clone() const {
	// Java: new Animation( Math.round( 1 / delay ), looped ).frames( frames )
	// Math.round is floor(x + 0.5), not C's round-half-away-from-zero: the
	// negative half and the NaN/Infinity saturation matter here because
	// delay can be any float (0 gives fps Integer.MAX_VALUE, NaN gives 0).
	const int fps = spd::Math::round(1.0f / delay);
	Animation copy(fps, looped);
	copy.frames = frames;
	return copy;
}

void MovieClip::update() {
	Image::update();
	if (!paused) {
		updateAnimation();
	}
}

bool MovieClip::looping() {
	return curAnim && curAnim->looped;
}

void MovieClip::updateAnimation() {
	if (curAnim && curAnim->delay > 0 && (curAnim->looped || !finished)) {
		const int lastFrame = curFrame;

		frameTimer += Game::elapsed;
		while (frameTimer > curAnim->delay) {
			frameTimer -= curAnim->delay;
			if (curFrame >= static_cast<int>(curAnim->frames.size()) - 1) {
				if (curAnim->looped) {
					curFrame = 0;
				} else {
					curFrame = static_cast<int>(curAnim->frames.size()) - 1;
					frameTimer = 0;
				}
				finished = true;
				if (listener != nullptr) {
					listener->onComplete(*curAnim);
					// Java checks whether the listener nulled curAnim.
					if (!curAnim) return;
				}
			} else {
				curFrame++;
			}
		}

		if (curFrame != lastFrame) {
			frame(curAnim->frames[static_cast<size_t>(curFrame)]);
		}
	}
}

void MovieClip::play(const spd::Ref<Animation>& anim) {
	play(anim, false);
}

void MovieClip::play(const spd::Ref<Animation>& anim, bool force) {
	if (!force && curAnim && curAnim == anim &&
	    (curAnim->looped || !finished)) {
		return;
	}

	curAnim = anim;
	curFrame = 0;
	finished = false;
	frameTimer = 0;

	if (anim && !anim->frames.empty()) {
		frame(anim->frames[0]);
	}
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
