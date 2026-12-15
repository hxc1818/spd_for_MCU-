// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// AlarmTrap (SPN v4.0.3), implementation. AlarmTrap.h owns the scope and the
// guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap";

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy):
// a silent skip would act on missing state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java's instance initializer (:35-38).
AlarmTrap::AlarmTrap() {
	color = RED;
	shape = DOTS;
}

// Java: @Override public void activate() (:40-53)
void AlarmTrap::activate() {
	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AlarmTrap::activate: Dungeon.level is null (AlarmTrap.java:43)");
	}

	// Java: for (Mob mob : Dungeon.level.mobs) mob.beckon(pos); (:43-45)
	for (const spd::Ref<actors::mobs::Mob>& mob : level->mobs) {
		mob->beckon(pos);
	}

	// Java: if (Dungeon.level.heroFOV[pos]) (:47). An out-of-range pos is
	// Java's ArrayIndexOutOfBoundsException on the boolean[].
	if (pos < 0 || static_cast<size_t>(pos) >= level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"AlarmTrap::activate: pos %d, heroFOV length %d", pos,
			static_cast<int>(level->heroFOV.size()));
	}
	if (level->heroFOV[static_cast<size_t>(pos)] != 0) {
		// Java: GLog.w(Messages.get(this, "alarm")); (:48)
		//        CellEmitter.center(pos).start(Speck.factory(Speck.SCREAM),
		//                                        0.3f, 3); (:49)
		unportedMethod("AlarmTrap::activate(hero in FOV)",
		               "GLog and CellEmitter/Speck");
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.ALERT); (:52) -- audio only:
	// the sound layer is unported and carries no headless game state.
}

const char* AlarmTrap::javaClassName() const {
	return kName;
}

bool AlarmTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* AlarmTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap",
	AlarmTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
