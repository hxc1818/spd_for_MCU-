// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// HoldFast (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/HoldFast.java (122 lines): the Warrior HOLD_FAST talent's guard
//   stance. The buff only lives while its target stays on the cell it was
//   applied on (`pos`); armorBonus() rolls the talent's block range capped by
//   the hero's armour (or the flat 6 for a Warrior) and buffDecayFactor()
//   slows the buff's decay by talent points.
//
// UNPORTED PARTS (refused loudly, never silently wrong):
//   * armorBonus()'s non-Warrior branch calls Armor::buffedLvl(), which is a
//     loud stub whenever Dungeon.hero is set (Item.cpp);
//   * desc() reads Dungeon.hero and refuses when there is none, exactly like
//     Java's NPE.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class HoldFast : public Buff {
public:
	// Java's instance initializer (:38-40): POSITIVE only.
	HoldFast();

	// Java: public int pos = -1; (:42) -- the guarded cell.
	int32_t pos = -1;

	// Java: @Override public boolean act() (:44-52).
	bool act() override;

	// Java: public int armorBonus() (:54-71).
	int32_t armorBonus();

	// Java: public static float buffDecayFactor(Char target) (:73-89).
	static float buffDecayFactor(Char& target);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String desc() override;

	// Java (:109-121): the "pos" save key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
