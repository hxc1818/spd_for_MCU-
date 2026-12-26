// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// PhaseShift (SPN v4.0.3), implementation. PhaseShift.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/PhaseShift.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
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
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.PhaseShift";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// -fno-rtti `ch instanceof Mob`: Char has no Mob seam (Mob is not Bundlable and
// Char only exposes asHero()). Every Char class in the Java actors.mobs
// package -- including its npcs and bosses -- extends Mob, and nothing else in
// that package is a Char, so the package prefix is the faithful test.
bool isMob(const actors::Char& ch) {
	const char* const prefix =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.";
	return std::strncmp(ch.javaClassName(), prefix, std::strlen(prefix)) == 0;
}

// Linker anchor: affectTarget() names Paralysis through affect<T>() and the
// dotted string only, so a static archive could drop Paralysis.cpp and its
// registration. The never-invoked thunk keeps it; the volatile read in
// affectTarget() keeps the thunk.
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// Java's instance initializer (:33-39).
PhaseShift::PhaseShift() {
	image_ = sprites::ItemSpriteSheet::PHASE_SHIFT;
	usesTargeting = true;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 6.
	talentChance = 1.0f / 6.0f;
}

// Java (:42-64).
void PhaseShift::affectTarget(mechanics::Ballistica& bolt,
                              actors::hero::Hero& hero) {
	(void)hero;
	if (!bolt.collisionPos.has_value()) {
		// The Ballistica constructor always sets collisionPos, so Java's
		// unboxing never saw null; keep the guard as a contract.
		spd::throwJavaException("NullPointerException",
		                        "PhaseShift::affectTarget: collisionPos is "
		                        "null (Java would unbox null)");
	}
	actors::Char* const ch = actors::Actor::findChar(*bolt.collisionPos);

	if (ch != nullptr) {
		if (scrolls::ScrollOfTeleportation::teleportChar(*ch)) {
			if (isMob(*ch)) {
				actors::mobs::Mob* const mob =
					static_cast<actors::mobs::Mob*>(ch);
				if (mob->state == mob->HUNTING) {
					mob->state = mob->WANDERING;
				}
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"PhaseShift::affectTarget: Dungeon.level is null "
						"(Java NPE'd at Dungeon.level.randomDestination, "
						"PhaseShift.java:52)");
				}
				mob->beckon(Dungeon::level->randomDestination(ch));
			}
			if (!actors::Char::hasProp(ch, actors::Char::Property::BOSS) &&
			    !actors::Char::hasProp(ch,
			                           actors::Char::Property::MINIBOSS)) {
				(void)kLinkParalysis;
				actors::buffs::Buff::affect<actors::buffs::Paralysis>(
					requireCharRef(*ch, "PhaseShift::affectTarget"),
					kParalysis, actors::buffs::Paralysis::DURATION);
			}
		}
	} else {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
	}
	onSpellused();
}

// Java (:66-70).
int PhaseShift::value() {
	return static_cast<int>(60 * (quantity() / 6.0f));
}

// Java (:72-74).
int PhaseShift::energyVal() {
	return static_cast<int>(12 * (quantity() / 6.0f));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PhaseShift::javaClassName() const {
	return kName;
}

const messages::MessageClass* PhaseShift::staticMessageClass() {
	static const messages::MessageClass kPhaseShiftClass{
		kName, TargetedSpell::staticMessageClass()};
	return &kPhaseShiftClass;
}

const messages::MessageClass* PhaseShift::messageClass() const {
	return staticMessageClass();
}

bool PhaseShift::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TargetedSpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPhaseShift = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.PhaseShift",
	PhaseShift);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
