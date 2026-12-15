// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   MeatPie.java (98 lines):
//
//   * the instance initializer's data (:35-38): energy = Hunger.STARVING*2;
//   * value() (:46-49): 40 * quantity;
//   * satisfy() (:40-44) starts with Food's real challenge divisor; the
//     WellFed buff it then applies is ported, but Buff::affect takes a
//     Ref<Char> and satisfy only has the raw Hero borrow, so the application
//     is refused loudly after the base call (see the .cpp).
//
// NOT PORTED -- no C++ base exists: the nested alchemy Recipe (:51-97) extends
// items.Recipe, which is unported. It is a recipe-table entry with no headless
// caller, so there is nothing to stub.
//
// ASSETS: image = ItemSpriteSheet.MEAT_PIE (:36) is an unported asset id, so
// the field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: MeatPie adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class MeatPie : public Food {
public:
	const char* javaClassName() const override;

	// Java (:35-38): the instance initializer.
	MeatPie();
	~MeatPie() override = default;

	// Java (:40-44). The WellFed application is a loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:46-49).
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
