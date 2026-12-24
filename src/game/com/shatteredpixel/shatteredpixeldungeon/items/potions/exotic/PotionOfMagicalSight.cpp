// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfMagicalSight (SPN v4.0.3), implementation. PotionOfMagicalSight.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMagicalSight.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSight.h"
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
	"PotionOfMagicalSight";
const char* const kMagicalSight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight";

// MagicalSight is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::buffs::MagicalSight> (*volatile const kLinkMagicalSight)() =
	[]() { return spd::makeRef<actors::buffs::MagicalSight>(); };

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

// Java (:38-44).
PotionOfMagicalSight::PotionOfMagicalSight() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_MAGISIGHT;
}

void PotionOfMagicalSight::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfMagicalSight::apply: hero is null (Java NPE'd at "
			"hero.buff, Buff.java:176)");
	}

	// Java (:39).
	identify(true);

	// Java (:40): Buff.prolong(hero, MagicalSight.class,
	// MagicalSight.DURATION).
	(void)kLinkMagicalSight;
	actors::buffs::Buff::prolong<actors::buffs::MagicalSight>(
		refOf(*hero, "PotionOfMagicalSight::apply"), kMagicalSight,
		actors::buffs::MagicalSight::DURATION);

	// Java (:41): SpellSprite.show(hero, SpellSprite.VISION) -- VFX only, and
	// SpellSprite is unported.

	// Java (:42): Dungeon.observe(). The ported observe() is a loud stub; a
	// caller that must run it installs Dungeon::setObserveHookForTest.
	Dungeon::observe();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfMagicalSight::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfMagicalSight::staticMessageClass() {
	static const messages::MessageClass kPotionOfMagicalSightClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfMagicalSightClass;
}

const messages::MessageClass* PotionOfMagicalSight::messageClass() const {
	return staticMessageClass();
}

bool PotionOfMagicalSight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfMagicalSight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfMagicalSight",
	PotionOfMagicalSight);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
