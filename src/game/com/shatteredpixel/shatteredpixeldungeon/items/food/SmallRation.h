// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   SmallRation.java (38 lines):
//
//   * the instance initializer's data (:29-32): energy = Hunger.HUNGRY/2;
//   * value() (:34-37): 10 * quantity (the same formula Food uses, but Java
//     overrides it, so the override is kept).
//
// ASSETS: image = ItemSpriteSheet.OVERPRICED (:30) is an unported asset id, so
// the field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: SmallRation adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class SmallRation : public Food {
public:
	const char* javaClassName() const override;

	// Java (:29-32): the instance initializer.
	SmallRation();
	~SmallRation() override = default;

	// Java (:34-37).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
