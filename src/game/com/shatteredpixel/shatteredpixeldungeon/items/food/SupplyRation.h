// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   SupplyRation.java (76 lines):
//
//   * the instance initializer's data (:36-41): energy = 2*Hunger.HUNGRY/3
//     and bones = false;
//   * eatingTime() (:43-55): the talent table is ported, so a hero with any
//     of the six meal talents eats in 0 turns instead of 1. Dungeon.hero is
//     null in this build; like Food::eatingTime, the port takes the
//     no-talent branch when there is no hero.
//   * value() (:71-74): 10 * quantity.
//   * satisfy() (:57-69) starts with Food's real challenge divisor and the
//     +5 HP heal; the sprite status text, CloakOfShadows lookup and
//     ScrollOfRecharging are loud stubs after the base call.
//
// ASSETS: image = ItemSpriteSheet.SUPPLY_RATION (:37) is an unported asset id,
// so the field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: SupplyRation adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class SupplyRation : public Food {
public:
	const char* javaClassName() const override;

	// Java (:36-41): the instance initializer.
	SupplyRation();
	~SupplyRation() override = default;

	// Java (:43-55).
	float eatingTime() override;

	// Java (:57-69). The sprite/cloak/scroll tail is a loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:71-74).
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
