// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.EmoIcon.
// See EmoIcon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/EmoIcon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

#include <algorithm>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using scenes::PixelScene;
using sprites::CharSprite;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Texture;
using watabou::utils::PointF;
using watabou::utils::Random;

// Java: public EmoIcon( CharSprite owner ) (:33-40)
EmoIcon::EmoIcon(CharSprite* owner, const spd::Ref<Texture>& icon)
    : Image(icon), owner(owner) {
	// Java: GameScene.add( this ); -- the caller adds the icon (see header).
}

// Java: @Override public void update() (:42-68)
void EmoIcon::update() {
	Image::update();

	if (visible) {
		if (growing) {
			scale.set(std::min(scale.x + Game::elapsed * timeScale, maxSize));
			if (scale.x >= maxSize) {
				growing = false;
			}
		} else {
			scale.set(std::max(scale.x - Game::elapsed * timeScale, 1.0f));
			if (scale.x <= 1) {
				growing = true;
			}
		}

		if (camera() != nullptr) {
			if (owner != nullptr) {
				// Java: PointF center = centerPoint();
				//   x = PixelScene.align(camera, owner.x + owner.width() - center.x);
				//   y = PixelScene.align(camera, owner.y - center.y);
				spd::throwJavaException(
				    "UnsupportedOperationException",
				    "EmoIcon::update: CharSprite is not ported (EmoIcon.java:57-63)");
			}
		}
	}
}

// Java: protected PointF centerPoint() (:70-72)
PointF EmoIcon::centerPoint() const {
	return PointF(widthScaled() / 2.0f, heightScaled() / 2.0f);
}

// Java: public Sleep( CharSprite owner ) (:72-91)
EmoIcon::Sleep::Sleep(CharSprite* owner, const spd::Ref<Texture>& icon)
    : EmoIcon(owner, icon) {
	maxSize = 1.2f;
	timeScale = 0.5f;

	scale.set(Random::Float(1, maxSize));

	if (owner != nullptr) {
		// Java: x = owner.x + owner.width - width / 2; y = owner.y - height;
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "EmoIcon::Sleep: CharSprite is not ported (EmoIcon.java:85-86)");
	}
}

// Java: @Override protected PointF centerPoint() (:93-96)
PointF EmoIcon::Sleep::centerPoint() const {
	// centered and significantly up
	return PointF(widthScaled() / 2.0f, 4.0f + heightScaled() / 2.0f);
}

// Java: public Alert( CharSprite owner ) (:101-120)
EmoIcon::Alert::Alert(CharSprite* owner, const spd::Ref<Texture>& icon)
    : EmoIcon(owner, icon) {
	maxSize = 1.3f;
	timeScale = 2;

	scale.set(Random::Float(1, maxSize));

	if (owner != nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "EmoIcon::Alert: CharSprite is not ported (EmoIcon.java:114-115)");
	}
}

// Java: @Override protected PointF centerPoint() (:122-125)
PointF EmoIcon::Alert::centerPoint() const {
	// up and left, and centers at the bottom-left
	return PointF(2.5f + 0.25f * widthScaled(),
	              2.5f + 0.75f * heightScaled());
}

// Java: public Investigate( CharSprite owner ) (:130-151)
EmoIcon::Investigate::Investigate(CharSprite* owner,
                                  const spd::Ref<Texture>& icon)
    : EmoIcon(owner, icon) {
	maxSize = 1.3f;
	timeScale = 1.5f;

	scale.set(Random::Float(1, maxSize));

	if (owner != nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "EmoIcon::Investigate: CharSprite is not ported "
		    "(EmoIcon.java:144-145)");
	}
}

// Java: @Override protected PointF centerPoint() (:153-156)
PointF EmoIcon::Investigate::centerPoint() const {
	return PointF(2.5f + 0.25f * widthScaled(),
	              2.5f + 0.75f * heightScaled());
}

// Java: public Lost( CharSprite owner ) (:161-180)
EmoIcon::Lost::Lost(CharSprite* owner, const spd::Ref<Texture>& icon)
    : EmoIcon(owner, icon) {
	maxSize = 1.25f;
	timeScale = 1;

	scale.set(Random::Float(1, maxSize));

	if (owner != nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "EmoIcon::Lost: CharSprite is not ported (EmoIcon.java:174-175)");
	}
}

// Java: @Override protected PointF centerPoint() (:182-185)
PointF EmoIcon::Lost::centerPoint() const {
	return PointF(2.5f + 0.25f * widthScaled(),
	              2.5f + 0.75f * heightScaled());
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
