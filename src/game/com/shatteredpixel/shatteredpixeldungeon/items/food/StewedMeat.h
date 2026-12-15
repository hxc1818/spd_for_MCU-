// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   StewedMeat.java (79 lines):
//
//   * the instance initializer's data (:30-33): energy = Hunger.HUNGRY/2;
//   * value() (:35-38): 8 * quantity.
//
// NOT PORTED -- no C++ base exists: the three nested alchemy recipes
// oneMeat/twoMeat/threeMeat (:40-77) extend items.Recipe.SimpleRecipe, and
// items.Recipe is unported. They are recipe-table entries with no headless
// caller, so there is nothing to stub; the same policy is documented on
// ExoticPotion's nested recipe.
//
// ASSETS: image = ItemSpriteSheet.STEWED (:31) is an unported asset id, so the
// field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: StewedMeat adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class StewedMeat : public Food {
public:
	const char* javaClassName() const override;

	// Java (:30-33): the instance initializer.
	StewedMeat();
	~StewedMeat() override = default;

	// Java (:35-38).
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
