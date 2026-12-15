// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultRat
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultRat.java (54 lines)
//
// A dwarven-vault Rat: stealth gameplay enabled, tougher defense/hit, and a
// guaranteed DwarfToken drop.
//
// PORTED IN FULL: the instance initializer (:34-43) and attackSkill (:45-48).
//
// SEAM: description() (:50-53) prepends Messages.get(Rat.class, "desc") to
// super.description(). The mob Messages chain is unported and Mob's body is
// already the documented loud refusal, so the prefix is unreachable and the
// refusal is delegated unchanged (the Shaman::description precedent).
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultRat : public Rat {
public:
	VaultRat();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:45-48)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public String description() (:50-53)
	spd::String description() override;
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
