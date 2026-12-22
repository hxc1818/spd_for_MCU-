// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/VaultTokenDoor.java (138 lines)
//
// WHAT THIS IS: the dwarven-vault token door -- an IMMOVABLE OBJECT NPC that
// opens for a hero carrying 10+ DwarfTokens.
//
// PORTED:
//   * the instance initialiser (:47-52): spriteClass = VaultTokenDoorSprite
//     plus the IMMOVABLE and OBJECT properties;
//   * throwItems() (:54-60): the heap at pos is dropped one row below (Level
//     ::drop is a loud stub, see the .cpp);
//   * interact(Char) (:62-117): the non-hero path returns false; with a Hero
//     the dialog body is unported and refuses loudly;
//   * defenseSkill() = INFINITE_EVASION (:119-122), the no-op damage()
//     (:124-127), add() = false (:129-132) and reset() (:134-137).
//
// SEAMS (documented at each site in the .cpp):
//   * WndOptions/WndTitledMessage, the hero belongings token lookup, GLog,
//     Sample, ShatteredPixelDungeon.runOnRenderThread, Level::set,
//     GameScene.updateMap, ScrollOfMagicMapping and the door-destroy flow are
//     unported: with a Hero, interact() refuses before any of them.
//   * Level::drop and Heap.sprite.drop are unported: a heap on the door's
//     cell refuses, and an absent heap is Java's no-op.
//
// The class registers itself by hand in VaultTokenDoor.cpp, so the generated
// save registry drops its stub.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class VaultTokenDoor : public NPC {
public:
	VaultTokenDoor();
	~VaultTokenDoor() override = default;

	// Java: @Override public boolean interact(Char c) (:62-117). Overrides
	// NPC's fresh seam: false for a non-hero; with a Hero the dialog refuses.
	bool interact(Char* c) override;

	// Java: @Override public int defenseSkill(Char enemy) (:119-122)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public void damage(int dmg, Object src) (:124-127) --
	// the empty body: the door takes no damage.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean add(Buff buff) (:129-132) -- false: no
	// buff can ever attach.
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean reset() (:134-137)
	bool reset() override;

	// Java: @Override public String description() (Mob.java:1187-1189).
	spd::String description() override;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void throwItems() (:54-60)
	void throwItems() override;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
