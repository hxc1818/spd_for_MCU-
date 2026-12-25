// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfExperience (SPN v4.0.3), implementation. PotionOfExperience.h owns
// the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

}  // namespace

// Java (:32-38): icon = ItemSpriteSheet.Icons.POTION_EXP -- an unported asset
// id, so image keeps its base default (the Dagger policy) -- plus the data.
PotionOfExperience::PotionOfExperience() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_EXP;
	bones = true;
	talentFactor = 2.0f;
}

// Java (:41-46).
void PotionOfExperience::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfExperience::apply: hero is null (Java NPE'd at "
			"hero.sprite, PotionOfExperience.java:43)");
	}
	// Java (:42): identify(true).
	identify(true);
	// Java (:43): hero.sprite.showStatusWithIcon(...) -- VFX only.
	// Java (:44): hero.earnExp( hero.maxExp(), getClass() ).
	// Badges::validateLevelReached() is ported now, so grant the full level.
	hero->earnExp(hero->maxExp(), kName);
	// Java (:45): new Flare( 6, 32 ).color(0xFFFF00, true).show(...) -- VFX only.
}

// Java (:49-51).
int PotionOfExperience::value() {
	return isKnown() ? 50 * quantity() : Potion::value();
}

// Java (:54-56).
int PotionOfExperience::energyVal() {
	return isKnown() ? 10 * quantity() : Potion::energyVal();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfExperience::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfExperience::staticMessageClass() {
	static const messages::MessageClass kPotionOfExperienceClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfExperienceClass;
}

const messages::MessageClass* PotionOfExperience::messageClass() const {
	return staticMessageClass();
}

bool PotionOfExperience::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfExperience = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience",
	PotionOfExperience);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
