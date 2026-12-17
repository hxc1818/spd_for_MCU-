// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Enchanting.
// See Enchanting.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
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

// Java: public static void show( Char ch, Item item ) (:106-115)
void Enchanting::show(Char& ch, Item& item) {
	if (ch.sprite == nullptr || !ch.sprite->visible) {
		// Java NPEs on a null sprite; an invisible one is Java's early return.
		return;
	}

	// Java: Enchanting sprite = new Enchanting( item ) -- super( item.image(),
	// null ), then item.glowing().color. Assets provides the items texture;
	// the port needs it installed to slice the item's frame.
	const spd::Ref<watabou::noosa::Texture>& icon =
	    sprites::ItemSpriteSheet::itemsTexture();
	if (icon == nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "Enchanting::show: ItemSpriteSheet is not initialized "
		    "(Assets.Sprites.ITEMS)");
	}

	const watabou::utils::RectF* const frame =
	    sprites::ItemSpriteSheet::film.get(item.image());
	if (frame == nullptr) {
		// Java: film.height(image) NPEs when the item image has no rect.
		spd::throwJavaException(
		    "NullPointerException",
		    "Enchanting::show: no film frame for item image %d",
		    static_cast<int>(item.image()));
	}

	const sprites::ItemSprite::Glowing* const glowing = item.glowing();

	// Java (:112-114): sprite.target = ch; ch.sprite.parent.add( sprite ).
	showGlow(ch, icon, glowing != nullptr ? glowing->color : -1, frame);
}

// Port-only: Java show()'s sprite half (:112-114), with the caller supplying
// the constructor's asset seam (icon texture + glowing colour, -1 for none)
// and the film frame to slice the icon with.
void Enchanting::showGlow(Char& ch,
                         const spd::Ref<watabou::noosa::Texture>& icon,
                         int color,
                         const watabou::utils::RectF* frame) {
	if (ch.sprite == nullptr || !ch.sprite->visible ||
	    ch.sprite->parent == nullptr) {
		// Java NPEs on a null sprite or parent; headless there is no scene.
		return;
	}
	const spd::Ref<Enchanting> glow = spd::makeRef<Enchanting>(icon, color);
	if (frame != nullptr) glow->frame(*frame);
	glow->target = &ch;
	ch.sprite->parent->add(glow);
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
