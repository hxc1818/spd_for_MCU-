// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalCore
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   FungalCore.java (56 lines)
//
// The immobile fungal boss heart of the Blacksmith's quest: 300 HP, PASSIVE,
// IMMOVABLE and BOSS. It never spawns randomly and its death is what completes
// the quest.
//
// PORTED: the instance initializer (:29-39), reset() (:41-44),
// spawningWeight() (:46-49) and die()'s Mob half (:51-55).
//
// SEAM: `Blacksmith.Quest.beatBoss()` (:54) belongs to the unported Blacksmith
// NPC (actors/mobs/npcs, owned by another Wave 32A worker). die() runs Mob's
// real death first and then refuses loudly rather than silently skipping the
// quest completion (the RotHeart::die() precedent).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class FungalCore : public Mob {
public:
	FungalCore();

	const char* javaClassName() const override;

	// Java: @Override public boolean reset() (:41-44)
	bool reset() override;

	// Java: @Override public float spawningWeight() (:46-49)
	float spawningWeight() override;

	// Java: @Override public void die(Object cause) (:51-55). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

protected:
	// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
	// because this mob is IMMOVABLE. Reproduced for the representable state
	// (no heap on the cell); a HEAP-typed heap refuses at the unported drop.
	void throwItems() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
