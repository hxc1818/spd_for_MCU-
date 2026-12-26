// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfHaste (SPN v4.0.3), implementation. PotionOfHaste.h owns the port's
// scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

// Haste is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it.
spd::Ref<actors::buffs::Haste> (*volatile const kLinkHaste)() = []() {
	return spd::makeRef<actors::buffs::Haste>();
};

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfHaste::apply: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

PotionOfHaste::PotionOfHaste() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_HASTE;
}

// Java (:39-45).
void PotionOfHaste::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfHaste::apply: hero is null (Java NPE'd at "
			"hero.buff, Buff.java:176)");
	}

	// Java (:40).
	identify(true);

	// Java (:42).
	utils::GLog::w(messages::Messages::get(messageClass(), "energetic"));
	// Java (:43): Buff.prolong( hero, Haste.class, Haste.DURATION ).
	(void)kLinkHaste;
	actors::buffs::Buff::prolong<actors::buffs::Haste>(
		refOf(*hero), kHaste, actors::buffs::Haste::DURATION);
	// Java (:44): SpellSprite.show(hero, SpellSprite.HASTE, 1, 1, 0) -- the
	// effects package is unported.
}

// Java (:48-50).
int PotionOfHaste::value() {
	return isKnown() ? 40 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfHaste::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfHaste::staticMessageClass() {
	static const messages::MessageClass kPotionOfHasteClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfHasteClass;
}

const messages::MessageClass* PotionOfHaste::messageClass() const {
	return staticMessageClass();
}

bool PotionOfHaste::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfHaste = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
	PotionOfHaste);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
