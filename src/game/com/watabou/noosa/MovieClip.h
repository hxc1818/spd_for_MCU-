// SPD C++17 port -- com.watabou.noosa.MovieClip (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/MovieClip.java
//
// An Image that plays frame animations. Java's Animation holds `RectF[] frames`
// and has a method `frames(...)`; C++ cannot have both, so the field is
// `frames` and the builder is `setFrames(...)` (same values, same order).
//
// Both Java builders are ported:
//   * frames( RectF... )          -> setFrames( const std::vector<RectF>& )
//   * frames( TextureFilm, ... )  -> setFrames( const TextureFilm&,
//                                               std::initializer_list<int> )
// The film overload looks every id up in the film, exactly like Java's
// `film.get( frames[i] )` loop; a missing id is a port bug (Java would store
// null and NPE later), so it asserts.
#pragma once

#include <initializer_list>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class MovieClip : public Image {
public:
	class Animation {
	public:
		float delay = 0;
		std::vector<utils::RectF> frames;
		bool looped = false;

		Animation(int fps, bool looped);
		Animation& setFrames(const std::vector<utils::RectF>& newFrames);
		// Java: public Animation frames( TextureFilm film, Object... frames )
		Animation& setFrames(const TextureFilm& film,
		                     std::initializer_list<int> frameIds);
		Animation clone() const;
	};

	class Listener {
	public:
		virtual ~Listener() = default;
		virtual void onComplete(Animation& anim) = 0;
	};

	MovieClip() = default;
	explicit MovieClip(const spd::Ref<Texture>& tx) : Image(tx) {}

	void update() override;

	bool looping();

	void play(const spd::Ref<Animation>& anim);
	void play(const spd::Ref<Animation>& anim, bool force);

	bool paused = false;
	Listener* listener = nullptr;

protected:
	void updateAnimation();

	spd::Ref<Animation> curAnim;
	int curFrame = 0;
	float frameTimer = 0;
	bool finished = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
