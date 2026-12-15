// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/NPC.java (51 lines)
//
// WHAT THIS IS: the base class of the friendly, non-hostile mobs (shopkeepers,
// quest givers, the sheep, ...).
//
// PORTED:
//   * the instance initializer (:30-36): HP = HT = 1, EXP = 0,
//     alignment = NEUTRAL and state = PASSIVE;
//   * act() (:38-45): the heroFOV Bestiary bookkeeping, then super.act();
//   * beckon(int) (:47-49): a no-op, so an NPC never walks to a beckoned cell.
//
// SEAMS (each documented at its site in the .cpp):
//   * Bestiary is unported. With no hero there is no journal to update and the
//     call is skipped; with a hero present it is real state and refuses loudly
//     (the same hero-gated policy Trap.cpp uses).
//   * interact(Char): Char::interact is not ported (Char.h), so NPC declares a
//     fresh virtual seam. Its base body refuses loudly; subclasses (Sheep)
//     override it.
//   * beckon(int) is a C++ SHADOW, not an override: the frozen Mob.h declares
//     Mob::beckon non-virtual (DemonSpawner.h documents the same divergence).
//     Direct calls on an NPC dispatch to the no-op; Mob-typed calls skip it.
//
// NPC stays abstract exactly like Java's `abstract class NPC`: it does not
// implement javaClassName(), which Actor declares pure.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class NPC : public Mob {
public:
	NPC();
	~NPC() override = default;

	// Java: @Override protected boolean act() (:38-45)
	bool act() override;

	// Java: @Override public void beckon( int cell ) (:47-49) -- does nothing.
	// C++ SHADOW of the non-virtual Mob::beckon (see the header note).
	void beckon(int cell);

	// Java: inherited Char.interact(Char) (:232-... of Char.java). Char::interact
	// is not ported, so this is a fresh virtual seam, not a C++ override. The
	// base body refuses loudly; Sheep overrides it.
	virtual bool interact(Char* c);
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
