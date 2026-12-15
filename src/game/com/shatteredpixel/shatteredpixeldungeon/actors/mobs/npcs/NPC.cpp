// SPD-MCU -- port of ...actors.mobs.npcs.NPC (SPN v4.0.3), implementation.
// NPC.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

#include <cstddef>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

// Loud refusal for a dependency that has no port yet (the Mob.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper
// (the Mob-subclass naming rule).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:30-36). Mob's constructor ran first and set
// state = SLEEPING / alignment = ENEMY; this block is the NPC overrides.
NPC::NPC() {
	HP = HT = 1;
	EXP = 0;

	alignment = Alignment::NEUTRAL;
	state = PASSIVE;
}

// Java: @Override protected boolean act() (:38-45)
bool NPC::act() {
	levels::Level& level = levelOrThrow("NPC::act()");
	if (heroFovAt(level, pos, "NPC::act()")) {
		// Java: Bestiary.setSeen(getClass());
		// The bestiary is the hero's journal and is not ported. With no hero
		// there is no journal to update; with one, the update is real state and
		// refuses loudly (Trap::trigger's policy, Trap.cpp).
		if (Dungeon::hero != nullptr) {
			unportedMethod("NPC::act()", "Bestiary");
		}
	}

	return Mob::act();
}

// Java: @Override public void beckon( int cell ) (:47-49) -- the empty body.
void NPC::beckon(int cell) {
	(void)cell;
}

// Java: Char.interact(Char) -- not ported (Char.h). The base body of the seam
// refuses; Sheep's override runs its own logic without calling this.
bool NPC::interact(Char* c) {
	(void)c;
	unportedMethod("NPC::interact()", "Char::interact");
}

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
