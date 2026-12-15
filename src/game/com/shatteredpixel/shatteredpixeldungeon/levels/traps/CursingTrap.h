// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// CursingTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   CursingTrap.java (133 lines)
//
// PORTED:
//   * the instance initializer (:46-49): color = VIOLET, shape = WAVES;
//   * activate()'s heap sweep (:58-64): every upgradable, non-missile item in
//     the heap on the trap cell is cursed;
//   * curse(Hero) (:71-114) up to the first unported call: the priority/
//     canCurse split over the equipped weapon, second weapon and armor,
//     Collections.shuffle (Random::shuffle), and cursing the chosen item;
//   * curse(Item) (:116-132): cursed = cursedKnown = true, the Weapon/
//     Armor enchantment-or-glyph branches, and Item.updateQuickslot().
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * the heroFOV VFX block (:53-56): CellEmitter and Sample are particles/
//     audio; the heroFOV read itself is real and stays;
//   * EquipableItem.equipCursed(hero) and GLog.n (:112-113): equipCursed is a
//     loud stub (Hero::sprite, ShadowParticle, Sample), and GLog is unported;
//   * Weapon.Enchantment.randomCurse() / Armor.Glyph.randomCurse(): the
//     enchantment/glyph content families are unported loud stubs.
//
// A null Dungeon.level is Java's NPE at Dungeon.level.heroFOV; a null
// Dungeon.hero is Java's NPE at Dungeon.hero.pos. Both are raised as
// NullPointerException.
//
// The class registers itself by hand in CursingTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// The two parameter types are only borrowed here; the .cpp includes them.
namespace actors {
namespace hero {
class Hero;
}
}  // namespace actors
namespace items {
class Item;
}

namespace levels {
namespace traps {

class CursingTrap : public Trap {
public:
	// Java's instance initializer (:46-49).
	CursingTrap();

	// Java: @Override public void activate() (:51-69).
	void activate() override;

	// Java: public static void curse(Hero hero) (:71-114).
	static void curse(actors::hero::Hero& hero);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private static void curse(Item item) (:116-132).
	static void curse(items::Item& item);
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
