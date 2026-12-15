// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.AquaBrew (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/AquaBrew.java (79 lines)
//
// PORTED:
//   * the instance initializer (:31-35): talentChance = 1/OUT_QUANTITY; the
//     sprite assignment is an unported asset id (see below);
//   * shatter() (:37-51): a GeyserTrap is created at the cell with this brew
//     as its source; when a curUser exists and stands elsewhere, the
//     Ballistica(STOP_TARGET) aim's first cell past the collision becomes the
//     geyser's centre knock-back direction; then the geyser activates.
//     GeyserTrap (levels/traps/) and Ballistica (mechanics/) are ported, and
//     the water flood / knock-back they perform is real headless state.
//   * value()/energyVal() (:53-61), scaled by Recipe.OUT_QUANTITY, and the
//     Brew base values otherwise.
//   * identity: javaClassName(), the MessageClass chain
//     AquaBrew -> Brew -> Potion -> Item -> Object, isInstanceOf and the
//     SPD_REGISTER_CLASS registration.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the sprite (ItemSpriteSheet.BREW_AQUA, :32) is an unported asset id;
//     image_ keeps Item's default (the Dagger policy).
//   * the nested Recipe (:63-77): items.Recipe is unported alchemy/crafting
//     UI, so there is no C++ base to derive from and the subtree is skipped.
//     Its OUT_QUANTITY = 8 is still the constant the initializer and the
//     prices use, so it is mirrored as kOutQuantity below.
//
// BUNDLE: AquaBrew adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/Brew.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

class AquaBrew : public Brew {
public:
	const char* javaClassName() const override;

	// Java (:31-35).
	AquaBrew();
	~AquaBrew() override = default;

	// Java (:37-51).
	void shatter(int32_t cell) override;

	// Java (:53-56) / (:58-61).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
