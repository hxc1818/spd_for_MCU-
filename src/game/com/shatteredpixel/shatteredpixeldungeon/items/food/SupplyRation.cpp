// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation
// (SPN v4.0.3), implementation. SupplyRation.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SupplyRation.h"

#include <algorithm>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation";

}  // namespace

// Java (:36-41). image is an unported asset id (see the header).
SupplyRation::SupplyRation() {
	image_ = sprites::ItemSpriteSheet::SUPPLY_RATION;
	energy = 2.0f * Food::HUNGRY / 3.0f;
	bones = false;
}

// Java (:43-55). Same shape as Food::eatingTime: no hero means no talent.
float SupplyRation::eatingTime() {
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->hasTalent(actors::hero::Talent::IRON_STOMACH) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENERGIZING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::MYSTICAL_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::INVIGORATING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::FOCUSED_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENLIGHTENING_MEAL))) {
		return 0.0f;
	}
	return 1.0f;
}

// Java (:57-69).
void SupplyRation::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	// Java (:61): the direct heal is real.
	hero->HP = std::min(hero->HP + 5, hero->HT);
	// Java (:62): hero.sprite.showStatusWithIcon( CharSprite.POSITIVE, "5",
	//           FloatingText.HEALING );
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE, spd::String("5"),
			effects::FloatingText::HEALING);
	}
	// Java (:64-68): the cloak charge and the recharging scroll.
	const spd::Ref<items::Item> cloakItem = hero->belongings.getItem(
		"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
		"CloakOfShadows");
	if (cloakItem != nullptr) {
		items::artifacts::CloakOfShadows* const cloak =
			static_cast<items::artifacts::CloakOfShadows*>(cloakItem.get());
		cloak->directCharge(1);
		items::scrolls::ScrollOfRecharging::charge(*hero);
	}
}

// Java (:71-74).
int SupplyRation::value() {
	return 10 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SupplyRation::javaClassName() const {
	return kName;
}

const messages::MessageClass* SupplyRation::staticMessageClass() {
	static const messages::MessageClass kSupplyRationClass{
		kName, Food::staticMessageClass()};
	return &kSupplyRationClass;
}

const messages::MessageClass* SupplyRation::messageClass() const {
	return staticMessageClass();
}

bool SupplyRation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSupplyRation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation",
	SupplyRation);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
