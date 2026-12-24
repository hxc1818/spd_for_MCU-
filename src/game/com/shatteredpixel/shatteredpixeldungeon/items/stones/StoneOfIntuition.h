// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfIntuition (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfIntuition.java (225 lines)
//
// WHAT THIS IS: the InventoryStone that lets the hero guess the identity of an
// unidentified ring, potion or scroll, plus the nested IntuitionUseTracker
// buff that makes a second use shatter the stone.
//
// PORTED:
//   * usableOnItem() (:58-68): Ring/Potion/Scroll and their isKnown() -- all
//     three base classes are ported;
//   * desc() (:77-88): the base description plus break_info/break_warn,
//     looked up through the message chain and gated on Dungeon.hero's
//     IntuitionUseTracker buff (only with a hero, exactly like Java);
//   * IntuitionUseTracker (:90): the nested Buff with revivePersists = true.
//
// LOUD REFUSAL: onItemSelected() (:70-75) opens WndGuess, the guessing window
// (IconTitle, IconButton, ItemSprite, the identification handler's
// getUnknown() lists) -- all unported UI.
//
// NOT PORTED: the instance initializer's image (:54-56) and the whole
// WndGuess body (:94-223), including curGuess and its Potion/Scroll/Ring
// unknown lists.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfIntuition : public InventoryStone {
public:
	StoneOfIntuition();
	~StoneOfIntuition() override = default;

	// Java (:58-68). Real: Ring/Potion/Scroll and their known flags are
	// ported.
	bool usableOnItem(Item& item) const override;

	// Java (:70-75). LOUD REFUSAL: WndGuess.
	void onItemSelected(Item& item) override;

	// Java (:77-88).
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:90): public static class IntuitionUseTracker extends Buff
	// { { revivePersists = true; } };
	class IntuitionUseTracker;
};

class StoneOfIntuition::IntuitionUseTracker : public actors::buffs::Buff {
public:
	// Java's instance initializer (:90): revivePersists = true.
	IntuitionUseTracker();
	~IntuitionUseTracker() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
