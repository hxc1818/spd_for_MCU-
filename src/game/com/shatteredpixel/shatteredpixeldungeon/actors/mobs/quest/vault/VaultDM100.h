// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultDM100
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultDM100.java (53 lines)
//
// A dwarven-vault DM100: the same bolt AI, with the stealth gameplay states
// enabled, the vault sprite, tougher defense and one extra point of DR.
//
// PORTED IN FULL: the instance initializer (:31-41), attackSkill (:43-46) and
// drRoll (:48-52).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultDM100 : public DM100 {
public:
	VaultDM100();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:43-46)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:48-52)
	int32_t drRoll() override;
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
