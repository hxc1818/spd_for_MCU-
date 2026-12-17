// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Transmuting.
// See Transmuting.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Transmuting.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using items::Item;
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

// Java: public Transmuting( Item oldItem, Item newItem ) (:52-63)
Transmuting::Transmuting(Item& oldItem, Item& newItem)
    : Transmuting(spd::makeRef<sprites::ItemSprite>(&oldItem),
                  spd::makeRef<sprites::ItemSprite>(&newItem)) {}

// Java: public Transmuting( Talent oldTalent, Talent newTalent ) (:65-76)
Transmuting::Transmuting(actors::hero::Talent oldTalent,
                         actors::hero::Talent newTalent)
    : Transmuting(spd::makeRef<ui::TalentIcon>(oldTalent),
                  spd::makeRef<ui::TalentIcon>(newTalent)) {}

// Java: @Override public void update() (:106-152)
void Transmuting::update() {
	Component::update();

	if (passed == 0) {
		// Java dereferences target.sprite without a guard; the port skips the
		// block headless (no target or no linked sprite), where Java NPEs.
		if (target != nullptr && target->sprite != nullptr) {
			// Java: oldSprite.x = target.sprite.center().x - oldSprite.width()/2;
			//       oldSprite.y = target.sprite.y - oldSprite.height();
			//       (the same for newSprite; width()/height() include scale)
			oldSprite->x =
			    target->sprite->center().x - oldSprite->widthScaled() / 2.0f;
			oldSprite->y = target->sprite->y - oldSprite->heightScaled();

			newSprite->x =
			    target->sprite->center().x - newSprite->widthScaled() / 2.0f;
			newSprite->y = target->sprite->y - newSprite->heightScaled();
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

// Java: public static void show( Char ch, Item oldItem, Item newItem )
// (:154-162)
void Transmuting::show(Char& ch, Item& oldItem, Item& newItem) {
	// Java: if (!ch.sprite.visible) return; -- NPEs on a null sprite.
	if (ch.sprite == nullptr || !ch.sprite->visible) {
		return;
	}

	// Java: Transmuting sprite = new Transmuting( oldItem, newItem );
	//       sprite.target = ch; ch.sprite.parent.add( sprite );
	const spd::Ref<Transmuting> sprite =
	    spd::makeRef<Transmuting>(oldItem, newItem);
	sprite->target = &ch;
	if (ch.sprite->parent != nullptr) {
		ch.sprite->parent->add(sprite);
	}
}

// Java: public static void show( Char ch, Talent oldTalent, Talent newTalent )
// (:164-172)
void Transmuting::show(Char& ch, actors::hero::Talent oldTalent,
                       actors::hero::Talent newTalent) {
	if (ch.sprite == nullptr || !ch.sprite->visible) {
		return;
	}

	const spd::Ref<Transmuting> sprite =
	    spd::makeRef<Transmuting>(oldTalent, newTalent);
	sprite->target = &ch;
	if (ch.sprite->parent != nullptr) {
		ch.sprite->parent->add(sprite);
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
