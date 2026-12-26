// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfMindVision (SPN v4.0.3), implementation. PotionOfMindVision.h owns
// the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"PotionOfMindVision";
const char* const kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";

// MindVision is reached only through the registry (Buff::prolong) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it.
spd::Ref<actors::buffs::MindVision> (*volatile const kLinkMindVision)() =
	[]() { return spd::makeRef<actors::buffs::MindVision>(); };

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfMindVision::apply: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

PotionOfMindVision::PotionOfMindVision() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_MINDVIS;
}

// Java (:40-51).
void PotionOfMindVision::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfMindVision::apply: hero is null (Java NPE'd at "
			"hero.buff, Buff.java:176)");
	}

	// Java (:41).
	identify(true);

	// Java (:42): Buff.prolong( hero, MindVision.class, MindVision.DURATION ).
	(void)kLinkMindVision;
	actors::buffs::Buff::prolong<actors::buffs::MindVision>(
		refOf(*hero), kMindVision, actors::buffs::MindVision::DURATION);

	// Java (:43): SpellSprite.show(hero, SpellSprite.VISION, ...) -- the
	// effects package is unported.
	// Java (:44): Dungeon.observe(). The ported observe() is a loud stub; a
	// caller that must run it installs Dungeon::setObserveHookForTest (see
	// Dungeon.h). Calling it keeps Java's order and refuses loudly when the
	// hook is absent instead of silently skipping the sight update.
	Dungeon::observe();

	// Java (:46-50).
	if (Dungeon::level != nullptr) {
		utils::GLog::i(messages::Messages::get(
			messageClass(),
			Dungeon::level->mobs.size() > 0 ? "see_mobs" : "see_none"));
	}
}

// Java (:54-56).
int PotionOfMindVision::value() {
	return isKnown() ? 30 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfMindVision::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfMindVision::staticMessageClass() {
	static const messages::MessageClass kPotionOfMindVisionClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfMindVisionClass;
}

const messages::MessageClass* PotionOfMindVision::messageClass() const {
	return staticMessageClass();
}

bool PotionOfMindVision::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfMindVision = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision",
	PotionOfMindVision);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
