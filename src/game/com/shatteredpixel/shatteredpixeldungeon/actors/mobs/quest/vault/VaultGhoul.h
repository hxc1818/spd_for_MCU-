// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultGhoul
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultGhoul.java (61 lines)
//
// A dwarven-vault Ghoul that neither spawns nor follows a partner (partnerID
// is pinned to -2) but still buddies up with nearby ghouls for survival: while
// wandering or sleeping it is beckoned toward whatever a nearby VaultGhoul is
// investigating or hunting.
//
// PORTED IN FULL: the instance initializer (:33-43) and act() (:45-60).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultGhoul : public Ghoul {
public:
	VaultGhoul();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:45-60). Finds nearby ghouls
	// and is drawn to whatever they're targeting, then runs Ghoul's turn.
	bool act() override;
};

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
