// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat
// (SPN v4.0.3), implementation. PhantomMeat.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/PhantomMeat.h"

#include <algorithm>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";

}  // namespace

// Java (:36-39). image is an unported asset id (see the header).
PhantomMeat::PhantomMeat() {
	image_ = sprites::ItemSpriteSheet::PHANTOM_MEAT;
	energy = Food::STARVING;
}

// Java (:41-45).
void PhantomMeat::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	effect(hero);
}

// Java (:47-49).
int PhantomMeat::value() {
	return 30 * quantity();
}

// Java (:51-59).
void PhantomMeat::effect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PhantomMeat::effect: hero is null (Java NPE'd at hero.HT, "
			"PhantomMeat.java:53)");
	}
	// Java (:53).
	actors::buffs::Barkskin::conditionallyAppend(*hero, hero->HT / 4, 1);
	// Java (:54): Buff.affect(hero, Invisibility.class, DURATION).
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PhantomMeat::effect: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", hero->javaClassName());
	}
	actors::buffs::Buff::affect<actors::buffs::Invisibility>(
		hero->shared_from_this(),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility",
		actors::buffs::Invisibility::DURATION);
	// Java (:55-57).
	hero->HP = std::min(hero->HP + hero->HT / 4, hero->HT);
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE,
			spd::String(std::to_string(hero->HT / 4)),
			effects::FloatingText::HEALING);
	}
	potions::PotionOfHealing::cure(*hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PhantomMeat::javaClassName() const {
	return kName;
}

const messages::MessageClass* PhantomMeat::staticMessageClass() {
	static const messages::MessageClass kPhantomMeatClass{
		kName, Food::staticMessageClass()};
	return &kPhantomMeatClass;
}

const messages::MessageClass* PhantomMeat::messageClass() const {
	return staticMessageClass();
}

bool PhantomMeat::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPhantomMeat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat",
	PhantomMeat);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
