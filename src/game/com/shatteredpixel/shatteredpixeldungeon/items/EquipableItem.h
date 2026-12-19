// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// EquipableItem (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   EquipableItem.java (161 lines)
// for the part the item foundation needs:
//
//   * the instance initializer `bones = true` (:44-46), run by the
//     constructor exactly like Java's initializer block;
//   * actions() (:48-53) and the action constants (:41-42);
//   * activate() (:159), the empty default;
//   * timeToEquip() (:118-120), the 1f default;
//   * the doUnequip() overload pair (:124-157): the cursed/lost-inventory
//     gate, the time spend, the quickslot bookkeeping and the
//     collect-or-drop tail;
//   * equipCursed() (:113-116): the ShadowParticle burst on a linked sprite
//     (a headless hero has none) and the CURSED sample;
//   * doPickUp() (:55-65) fully wired: Item's pickup plus the
//     Document/GameScene identification hint;
//   * execute() (:69-92): the EQUIP branch's quickslot reassignment, the
//     UNEQUIP branch, and doDrop() (:94-99)/cast() (:101-111) over the
//     ported doUnequip().
//
// doEquip() stays pure virtual, exactly like Java's abstract method: the
// concrete item families implement it (KindOfWeapon::doEquip is ported;
// Armor::doEquip is still a stub in Armor.cpp).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class EquipableItem : public Item {
public:
	// Java (:41-42).
	static constexpr const char* AC_EQUIP = "EQUIP";
	static constexpr const char* AC_UNEQUIP = "UNEQUIP";

	// Java's instance initializer (:44-46).
	EquipableItem();

	// Java (:48-53). Fully ported: isEquipped()'s base body ignores the hero.
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:55-65): Item's pickup, then the Adventurer's Guide hint when the
	// item is unidentified and the IDing page has not been read yet.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:69-92). Fully ported over the quickslot and doEquip/doUnequip.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:94-99). Fully ported over doUnequip() and Item::doDrop().
	void doDrop(actors::hero::Hero* hero) override;

	// Java (:101-111). Fully ported over doUnequip() and Item::cast().
	void cast(actors::hero::Hero* user, int32_t dst) override;

	// Java (:113-116). The ShadowParticle burst is VFX (a headless hero has no
	// sprite); the CURSED sample plays.
	static void equipCursed(actors::hero::Hero* hero);

	// Java (:118-120). Fully ported.
	virtual float timeToEquip(actors::hero::Hero* hero);

	// Java (:122): public abstract boolean doEquip(Hero hero);
	virtual bool doEquip(actors::hero::Hero* hero) = 0;

	// Java (:124-153). Fully ported: the cursed/lost-inventory gate
	// (MagicImmune is a dotted-name buff query), hero.spend[AndNext](),
	// Dungeon.quickslot, Bag::collect and Dungeon.level.drop. The heap
	// sprite's drop is VFX.
	virtual bool doUnequip(actors::hero::Hero* hero, bool collect,
	                       bool single);

	// Java (:155-157): final in Java.
	bool doUnequip(actors::hero::Hero* hero, bool collect);

	// Java (:159): public void activate(Char ch) {} -- fully ported.
	virtual void activate(actors::Char* ch);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:67): protected static int slotOfUnequipped = -1;
	static int32_t slotOfUnequipped;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
