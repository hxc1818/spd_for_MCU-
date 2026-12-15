// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   ChargrilledMeat.java (44 lines):
//
//   * the instance initializer's data (:29-32): energy = Hunger.HUNGRY/2;
//   * value() (:34-37): 8 * quantity;
//   * the static cook(int) helper (:39-43), which only constructs and sets the
//     quantity, so it is fully portable.
//
// ASSETS: image = ItemSpriteSheet.STEAK (:30) is an unported asset id, so the
// field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: ChargrilledMeat adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class ChargrilledMeat : public Food {
public:
	const char* javaClassName() const override;

	// Java (:29-32): the instance initializer.
	ChargrilledMeat();
	~ChargrilledMeat() override = default;

	// Java (:34-37).
	int value() override;

	// Java (:39-43): public static Food cook(int quantity).
	static spd::Ref<Food> cook(int32_t quantity);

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
