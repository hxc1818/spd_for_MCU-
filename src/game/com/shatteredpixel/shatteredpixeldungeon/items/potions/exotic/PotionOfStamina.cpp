// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStamina
// (SPN v4.0.3), implementation. PotionOfStamina.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfStamina.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Stamina.h"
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
	"PotionOfStamina";
const char* const kStamina =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Stamina";

// Stamina is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::buffs::Stamina> (*volatile const kLinkStamina)() = []() {
	return spd::makeRef<actors::buffs::Stamina>();
};

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::prolong cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:37-42).
PotionOfStamina::PotionOfStamina() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_STAMINA;
}

void PotionOfStamina::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfStamina::apply: hero is null (Java NPE'd at hero.buff, "
			"Buff.java:176)");
	}

	// Java (:38).
	identify(true);

	// Java (:40): Buff.prolong(hero, Stamina.class, Stamina.DURATION).
	(void)kLinkStamina;
	actors::buffs::Buff::prolong<actors::buffs::Stamina>(
		refOf(*hero, "PotionOfStamina::apply"), kStamina,
		actors::buffs::Stamina::DURATION);

	// Java (:41): SpellSprite.show(hero, SpellSprite.HASTE, ...) -- VFX only,
	// and SpellSprite is unported.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfStamina::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfStamina::staticMessageClass() {
	static const messages::MessageClass kPotionOfStaminaClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfStaminaClass;
}

const messages::MessageClass* PotionOfStamina::messageClass() const {
	return staticMessageClass();
}

bool PotionOfStamina::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfStamina = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfStamina",
	PotionOfStamina);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
