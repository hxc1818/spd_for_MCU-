// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Dewdrop.java (157 lines)
//
// PORTED:
//   * the instance initializer (:45-50): stackable and dropsDownHeap. `image =
//     ItemSpriteSheet.DEWDROP` is an unported asset id (the Dagger policy);
//   * doPickUp() (:52-80): a non-full Waterskin absorbs the drop; otherwise the
//     terrain decides whether consumeDew() may force a heal (entrance/exit
//     tiles) -- Catalog (journal), GameScene.pickUp (toolbar) and Sample
//     (audio) are unported and skipped; Statistics.itemTypesDiscovered IS
//     updated through the class registry, exactly like Java's getClass();
//   * consumeDew() (:82-128): the 5%-of-HT heal, the SHIELDING_DEW talent's
//     Barrier overflow (Barrier is ported) and the "already_full" refusal.
//     VialOfBlood (the trinket) is unported: with no trinket equippable in
//     this build its delayBurstHealing() is false and totalHealMultiplier()
//     is 1, so Java's no-vial branches run (the WaterOfHealth reduction).
//     The delayed-Healing branch needs VialOfBlood.maxHealPerTurn() and
//     Healing::setHeal(..., applyVialEffect=true), which refuses loudly;
//   * isUpgradable()/isIdentified() (:130-138);
//   * merge() (:142-149) and quantity() (:151-155): a dewdrop stack is capped
//     at one.
//
// QUANTITY OVERRIDE: Item::quantity(int) is not virtual in the port, so
// Dewdrop::quantity(int) HIDES it rather than overriding it. Direct calls on a
// Dewdrop get Java's clamp; a call through Item& gets Item's setter (a
// documented base-class limit, not a silent behaviour change).
//
// -fno-rtti: the Messages chain is Dewdrop -> Item -> java.lang.Object and
// javaClassName() is the JVM binary name.
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Dewdrop : public Item {
public:
	Dewdrop();
	~Dewdrop() override = default;

	// Java (:52-80). NPEs like Java when hero is null, and throws Java's
	// ArrayIndexOutOfBoundsException for a cell outside the level map.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::doPickUp;

	// Java (:82-128). Static in Java; `hero` is a borrow like Item::actions'.
	static bool consumeDew(int32_t quantity, actors::hero::Hero* hero,
	                       bool force);

	// Java (:130-138).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:142-149).
	Item& merge(Item& other) override;

	// Java (:151-155). Hides the non-virtual base setter; see the header note.
	Item& quantity(int32_t value);
	// The base getter must stay visible: declaring any `quantity` above hides
	// every base overload of the same name, and callers read dew.quantity().
	using Item::quantity;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
