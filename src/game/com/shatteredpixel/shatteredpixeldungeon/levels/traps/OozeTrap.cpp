// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// OozeTrap (SPN v4.0.3), implementation. OozeTrap.h owns the scope and the
// guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/OozeTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.OozeTrap";

// The buffs the Java body names: Buff.affect/prolong take the dotted class
// name in the registry-based port.
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one (shared_from_this would hit
// bad_weak_ptr and terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"OozeTrap::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:35-38).
OozeTrap::OozeTrap() {
	color = GREEN;
	shape = DOTS;
}

// Java: @Override public void activate() (:40-55)
void OozeTrap::activate() {
	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"OozeTrap::activate: Dungeon.level is null (OozeTrap.java:44)");
	}

	// Java: for (int i : PathFinder.NEIGHBOURS9) (:43)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;

		// Java: Dungeon.level.solid[pos + i] -- an out-of-range cell is
		// Java's ArrayIndexOutOfBoundsException on the boolean[].
		if (cell < 0 || static_cast<size_t>(cell) >= level->solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"OozeTrap::activate: cell %d, solid length %d", cell,
				static_cast<int>(level->solid.size()));
		}
		if (level->solid[static_cast<size_t>(cell)] != 0) {
			continue;
		}

		// Java: Splash.at(pos + i, 0x000000, 5); (:45) -- pure VFX, no
		// headless state; the effects package is unported, so it is
		// skipped (CausticSlime's enemy.sprite.burst precedent).

		// Java: Char ch = Actor.findChar(pos + i); (:46)
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr && !ch->flying) {
			const spd::Ref<actors::Char> target = refOf(*ch);

			// Java: Buff.affect(ch, Ooze.class).set(Ooze.DURATION);
			// (:48)
			actors::buffs::Buff::affect<actors::buffs::Ooze>(target, kOoze)
				->set(actors::buffs::Ooze::DURATION);

			// Java: if (ch instanceof Mob)
			//           Buff.prolong(ch, Trap.HazardAssistTracker.class,
			//                        HazardAssistTracker.DURATION); (:49-51)
			if (isMob(*ch)) {
				actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
					target, kHazardAssistTracker,
					Trap::HazardAssistTracker::DURATION);
			}
		}
	}
}

const char* OozeTrap::javaClassName() const {
	return kName;
}

bool OozeTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* OozeTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.OozeTrap", OozeTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
