// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ExplosiveTrap (SPN v4.0.3), implementation. ExplosiveTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ExplosiveTrap.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java: `ch instanceof Mob` (Hero has no subclasses in the Java tree).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ExplosiveTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:34-37).
ExplosiveTrap::ExplosiveTrap() {
	color = ORANGE;
	shape = DIAMOND;
}

// Java: @Override public void activate() (:39-52)
void ExplosiveTrap::activate() {
	// Java: for (int i : PathFinder.NEIGHBOURS9)
	//           if (Actor.findChar(pos+i) instanceof Mob)
	//               Buff.prolong(Actor.findChar(pos+i),
	//                            HazardAssistTracker.class, DURATION);
	// (:42-46)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		actors::Char* const ch = actors::Actor::findChar(pos + offset);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}

	// Java: new Bomb().explode(pos); (:48)
	const spd::Ref<items::bombs::Bomb> bomb =
		spd::makeRef<items::bombs::Bomb>();
	bomb->explode(pos);

	// Java: if (reclaimed && !Dungeon.hero.isAlive())
	//           Badges.validateDeathFromFriendlyMagic(); (:49-51)
	if (reclaimed) {
		if (Dungeon::hero == nullptr) {
			// Java's short-circuit dereferences Dungeon.hero here: its NPE.
			spd::throwJavaException(
				"NullPointerException",
				"ExplosiveTrap::activate: Dungeon.hero is null "
				"(ExplosiveTrap.java:49)");
		}
		if (!Dungeon::hero->isAlive()) {
			unportedMethod("ExplosiveTrap::activate(reclaimed hero death)",
			               "Badges");
		}
	}
}

const char* ExplosiveTrap::javaClassName() const {
	return kName;
}

bool ExplosiveTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ExplosiveTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap",
	ExplosiveTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
