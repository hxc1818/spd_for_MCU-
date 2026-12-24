// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfEarthenArmor (SPN v4.0.3), implementation. PotionOfEarthenArmor.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfEarthenArmor.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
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
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfEarthenArmor";

}  // namespace

// Java (:35-39).
PotionOfEarthenArmor::PotionOfEarthenArmor() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_EARTHARMR;
}

void PotionOfEarthenArmor::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfEarthenArmor::apply: hero is null (Java NPE'd at "
			"hero.lvl, PotionOfEarthenArmor.java:38)");
	}

	// Java (:37).
	identify(true);

	// Java (:38): Barkskin.conditionallyAppend( hero, 2 + hero.lvl/3, 50 );
	// The call is direct, so Barkskin.cpp (and its registration) is linked
	// without an anchor.
	actors::buffs::Barkskin::conditionallyAppend(*hero, 2 + hero->lvl / 3, 50);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfEarthenArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfEarthenArmor::staticMessageClass() {
	static const messages::MessageClass kPotionOfEarthenArmorClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfEarthenArmorClass;
}

const messages::MessageClass* PotionOfEarthenArmor::messageClass() const {
	return staticMessageClass();
}

bool PotionOfEarthenArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfEarthenArmor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfEarthenArmor",
	PotionOfEarthenArmor);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
