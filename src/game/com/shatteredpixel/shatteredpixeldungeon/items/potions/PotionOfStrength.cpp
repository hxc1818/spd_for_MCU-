// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfStrength (SPN v4.0.3), implementation. PotionOfStrength.h owns the
// port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";

}  // namespace

// Java (:34-40): icon = ItemSpriteSheet.Icons.POTION_STRENGTH -- an unported
// asset id, so image keeps its base default (the Dagger policy) -- plus the
// data.
PotionOfStrength::PotionOfStrength() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_STRENGTH;
	unique = true;
	talentFactor = 2.0f;
}

// Java (:43-53).
void PotionOfStrength::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfStrength::apply: hero is null (Java NPE'd at "
			"hero.sprite, PotionOfStrength.java:47)");
	}

	// Java (:44).
	identify(true);

	// Java (:46): hero.STR++. The port's field is STR_ (Java's name STR is
	// also an accessor, Hero.h).
	hero->STR_++;

	// Java (:47).
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE, "1",
			effects::FloatingText::STRENGTH);
	}

	// Java (:49).
	utils::GLog::p(messages::Messages::get(messageClass(), "msg", hero->STR()));

	// Java (:51-52). Guard Dungeon::hero so headless unit tests that keep
	// Dungeon::hero null still pass.
	if (Dungeon::hero != nullptr) {
		Badges::validateStrengthAttained();
		Badges::validateDuelistUnlock();
	}
}

// Java (:56-58).
int PotionOfStrength::value() {
	return isKnown() ? 50 * quantity() : Potion::value();
}

// Java (:61-63).
int PotionOfStrength::energyVal() {
	return isKnown() ? 10 * quantity() : Potion::energyVal();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfStrength::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfStrength::staticMessageClass() {
	static const messages::MessageClass kPotionOfStrengthClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfStrengthClass;
}

const messages::MessageClass* PotionOfStrength::messageClass() const {
	return staticMessageClass();
}

bool PotionOfStrength::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfStrength = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength",
	PotionOfStrength);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
