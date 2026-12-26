// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfInvisibility (SPN v4.0.3), implementation. PotionOfInvisibility.h
// owns the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfInvisibility";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

// Invisibility is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it.
spd::Ref<actors::buffs::Invisibility> (*volatile const kLinkInvisibility)() =
	[]() { return spd::makeRef<actors::buffs::Invisibility>(); };

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfInvisibility::apply: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

PotionOfInvisibility::PotionOfInvisibility() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_INVIS;
}

// Java (:40-45).
void PotionOfInvisibility::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfInvisibility::apply: hero is null (Java NPE'd at "
			"hero.buff, Buff.java:176)");
	}

	// Java (:41).
	identify(true);

	// Java (:42): Buff.prolong( hero, Invisibility.class, Invisibility.DURATION ).
	(void)kLinkInvisibility;
	actors::buffs::Buff::prolong<actors::buffs::Invisibility>(
		refOf(*hero), kInvisibility, actors::buffs::Invisibility::DURATION);

	// Java (:43).
	utils::GLog::i(messages::Messages::get(messageClass(), "invisible"));
	// Java (:44): Sample.INSTANCE.play( Assets.Sounds.MELD ) -- audio only.
}

// Java (:48-50).
int PotionOfInvisibility::value() {
	return isKnown() ? 40 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfInvisibility::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfInvisibility::staticMessageClass() {
	static const messages::MessageClass kPotionOfInvisibilityClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfInvisibilityClass;
}

const messages::MessageClass* PotionOfInvisibility::messageClass() const {
	return staticMessageClass();
}

bool PotionOfInvisibility::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfInvisibility = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
	PotionOfInvisibility);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
