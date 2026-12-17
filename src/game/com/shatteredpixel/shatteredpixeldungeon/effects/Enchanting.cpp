// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Enchanting.
// See Enchanting.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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

	if (target != nullptr && target->sprite != nullptr) {
		// Java:
		//   x = target.sprite.center().x - width() / 2;
		//   y = target.sprite.y - 8 - height()/2;
		x = target->sprite->center().x - widthScaled() / 2.0f;
		y = target->sprite->y - 8 - heightScaled() / 2.0f;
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
	if (ch.sprite == nullptr || !ch.sprite->visible) {
		// Java NPEs on a null sprite; an invisible one is Java's early return.
		return;
	}
	// Java: Enchanting sprite = new Enchanting( item );
	//       sprite.target = ch; ch.sprite.parent.add( sprite );
	// The Char.sprite half is live; the asset half is not: the port's
	// Enchanting(icon, color) needs the item's icon texture and glowing colour,
	// and Item::glowing()/ItemSprite::Glowing are unported.
	spd::throwJavaException(
	    "UnsupportedOperationException",
	    "Enchanting::show: needs ItemSprite::Glowing/Item::glowing() "
	    "(Enchanting.java:111-117)");
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
