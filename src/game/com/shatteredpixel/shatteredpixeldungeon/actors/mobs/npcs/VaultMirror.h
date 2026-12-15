// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultMirror
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/VaultMirror.java (207 lines)
//
// WHAT THIS IS: the dwarven-vault reward mirror -- an IMMOVABLE OBJECT NPC that
// hands the hero one class-specific reward (a BrokenSeal, MagesStaff,
// CloakOfShadows, SpiritBow, MirrorSword or HolyTome).
//
// PORTED:
//   * the instance initialiser (:52-57): spriteClass = VaultMirrorSprite plus
//     the IMMOVABLE and OBJECT properties;
//   * throwItems() (:59-65): the heap at pos is dropped one row below (Level
//     ::drop is a loud stub, see the .cpp);
//   * createReward(HeroClass) (:69-99): the pushed generator and all six
//     branches, each calling the concrete item's methods in Java's order;
//   * interact(Char) (:101-158): the non-hero path returns false; with a Hero
//     the window body is unported and refuses loudly;
//   * defenseSkill() = INFINITE_EVASION (:160-163), the no-op damage()
//     (:165-168), add() = false (:170-173) and reset() (:175-178);
//   * storeInBundle/restoreFromBundle (:180-196) with Java's "reward" key.
//
// SEAMS (documented at each site in the .cpp):
//   * WndOptions/WndTitledMessage, the hero pickup flow, GLog and the Imp
//     quest are unported: with a Hero, interact() refuses before any of them.
//   * Level::drop and Heap.sprite.drop are unported: a heap on the mirror's
//     cell refuses, and an absent heap is Java's no-op.
//   * Armor::Glyph::random() and Weapon::enchant() are themselves loud stubs
//     in this build -- createReward() notes where each refuses.
//
// The class registers itself by hand in VaultMirror.cpp, so the generated save
// registry drops its stub.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class VaultMirror : public NPC {
public:
	VaultMirror();
	~VaultMirror() override = default;

	// Java: public Item reward = null; (:67). A Ref: Java's field pins the
	// item; an empty Ref is the null.
	spd::Ref<items::Item> reward;

	// Java: public void createReward(HeroClass cls) (:69-99). Pushes a fresh
	// generator (some heroes draw RNG here, some do not), fills `reward`, then
	// pops it.
	void createReward(hero::HeroClass cls);

	// Java: @Override public boolean interact(Char c) (:101-158). Overrides
	// NPC's fresh seam: false for a non-hero; with a Hero the UI body refuses.
	bool interact(Char* c) override;

	// Java: @Override public int defenseSkill(Char enemy) (:160-163)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public void damage(int dmg, Object src) (:165-168) --
	// the empty body: the mirror takes no damage.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean add(Buff buff) (:170-173) -- false: no
	// buff can ever attach.
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean reset() (:175-178)
	bool reset() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:182-188)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:190-196)
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// Java (:198-206): public static class MirrorSword extends Greatsword.
	//
	// DEVIATION, documented prominently: Greatsword is NOT ported in this
	// worktree (no Greatsword.h/.cpp exists), so this extends the closest
	// ported base instead -- items::weapon::melee::MeleeWeapon, which is
	// Greatsword's own base class. `unique = true` (the vault-only rule) is
	// the only Java state reproduced. Everything Greatsword adds is therefore
	// MISSING: its tier/min/max damage, STR requirement, delay, accuracy and
	// the Duelist ability tables -- MirrorSword behaves like a bare
	// MeleeWeapon until Greatsword is ported. Its Messages chain is
	// MeleeWeapon's as well (Greatsword's and MirrorSword's own message
	// entries do not exist in this port).
	class MirrorSword : public items::weapon::melee::MeleeWeapon {
	public:
		MirrorSword();
		~MirrorSword() override = default;

		const char* javaClassName() const override;
	};

protected:
	// Java: @Override protected void throwItems() (:59-65)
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
