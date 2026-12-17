// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Enchanting.
// See Enchanting.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using items::Item;
using watabou::noosa::Game;

// Asset seam for Java's Enchanting( Item item ) (:51-63).
Enchanting::Enchanting(const spd::Ref<watabou::noosa::Texture>& icon, int color)
    : Image(icon), color(color) {
	// originToCenter(); -- commented out in Java (:53), preserved.

	phase = Phase::FADE_IN;
	duration = FADE_IN_TIME;
	passed = 0;
}

// Java: @Override public void update() (:65-107)
void Enchanting::update() {
	Image::update();

	if (target != nullptr) {
		if (target->sprite != nullptr) {
			// Java:
			//   x = target.sprite.center().x - width() / 2;
			//   y = target.sprite.y - 8 - height()/2;
			// TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
			// (Char.cpp) must land before Char.sprite can be non-null.
			spd::throwJavaException(
			    "UnsupportedOperationException",
			    "Enchanting::update: Char.sprite back-reference is a Wave 42 "
			    "seam (Enchanting.java:70-71)");
		}
	}

	switch (phase) {
	case Phase::FADE_IN:
		alpha(passed / duration * ALPHA);
		scale.set(passed / duration);
		break;
	case Phase::STATIC:
		if (color != -1) {
			tint(color, passed / duration * 0.8f);
		}
		break;
	case Phase::FADE_OUT:
		alpha((1 - passed / duration) * ALPHA);
		scale.set(1 + passed / duration);
		break;
	}

	if ((passed += Game::elapsed) > duration) {
		switch (phase) {
		case Phase::FADE_IN:
			phase = Phase::STATIC;
			duration = STATIC_TIME;
			break;
		case Phase::STATIC:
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

// Java: public static void show( Char ch, Item item ) (:109-118)
void Enchanting::show(Char& ch, Item& item) {
	(void)item;
	// Java: if (!ch.sprite.visible) return; ... ch.sprite.parent.add( sprite );
	// TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
	// (Char.cpp) must land before Char.sprite can be non-null; the ItemSprite
	// constructor stays the other seam.
	if (ch.sprite == nullptr) {
		return;
	}
	spd::throwJavaException(
	    "UnsupportedOperationException",
	    "Enchanting::show: Char.sprite back-reference and ItemSprite are "
	    "Wave 42 seams (Enchanting.java:111-117)");
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
