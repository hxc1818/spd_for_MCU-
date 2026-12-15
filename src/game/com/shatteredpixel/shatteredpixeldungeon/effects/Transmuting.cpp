// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Transmuting.
// See Transmuting.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Transmuting.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using watabou::noosa::Game;
using watabou::noosa::Image;

// The shared body of Java's two constructors (:52-84).
Transmuting::Transmuting(const spd::Ref<Image>& oldSprite,
                         const spd::Ref<Image>& newSprite)
    : oldSprite(oldSprite), newSprite(newSprite) {
	oldSprite->originToCenter();
	add(this->oldSprite);
	newSprite->originToCenter();
	add(this->newSprite);

	oldSprite->alpha(0.0f);
	newSprite->alpha(0.0f);

	phase = Phase::FADE_IN;
	duration = FADE_IN_TIME;
	passed = 0;
}

// Java: @Override public void update() (:106-152)
void Transmuting::update() {
	Component::update();

	if (passed == 0) {
		if (target != nullptr) {
			if (target->sprite != nullptr) {
				// Java:
				//   oldSprite.x = target.sprite.center().x - oldSprite.width()/2;
				//   oldSprite.y = target.sprite.y - oldSprite.height();
				//   (same for newSprite)
				spd::throwJavaException(
				    "UnsupportedOperationException",
				    "Transmuting::update: CharSprite is not ported "
				    "(Transmuting.java:111-117)");
			}
		}
	}

	switch (phase) {
	case Phase::FADE_IN:
		oldSprite->alpha(passed / duration * ALPHA);
		oldSprite->scale.set(passed / duration);
		break;
	case Phase::TRANSMUTING:
		oldSprite->alpha((TRANSMUTING_TIME - passed) / duration * ALPHA);
		newSprite->alpha(passed / duration * ALPHA);
		break;
	case Phase::FADE_OUT:
		newSprite->alpha((1 - passed / duration) * ALPHA);
		newSprite->scale.set(1 + passed / duration);
		break;
	}

	if ((passed += Game::elapsed) > duration) {
		switch (phase) {
		case Phase::FADE_IN:
			phase = Phase::TRANSMUTING;
			duration = TRANSMUTING_TIME;
			break;
		case Phase::TRANSMUTING:
			phase = Phase::FADE_OUT;
			duration = FADE_OUT_TIME;
			break;
		case Phase::FADE_OUT:
			kill();
			break;
		}

		passed = 0;
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
