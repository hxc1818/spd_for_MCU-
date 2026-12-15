// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// CurseInfusion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   CurseInfusion.java (119 lines):
//
//   * the instance initializer (:37-41): talentChance = 1/OUT_QUANTITY;
//   * usableOnItem() (:44-46): an upgradable EquipableItem, a Wand or the
//     SpiritBow;
//   * onItemSelected() (:48-92): cursed = true, then the Weapon/Armor/Wand/
//     RingOfMight dispatch. The enchantment and glyph factories are loud stubs
//     in the ported Weapon/Armor, so a weapon or armor with (or without) an
//     enchantment refuses loudly there; a plain item, wand or ring still runs
//     the ported part.
//   * value()/energyVal() (:94-102).
//
// NOT PORTED: CellEmitter/ShadowParticle/Sample VFX, Badges and the nested
// Recipe (Recipe is unported).
//
// BUNDLE: CurseInfusion adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class CurseInfusion : public InventorySpell {
public:
	// Java's instance initializer (:37-41).
	CurseInfusion();
	~CurseInfusion() override = default;

	// Java (:44-46). protected in Java; public here so callers and tests can
	// reach it.
	bool usableOnItem(Item& item) override;

	// Java (:48-92). protected in Java; public here.
	void onItemSelected(Item& item) override;

	// Java (:94-98) / (:100-102).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
