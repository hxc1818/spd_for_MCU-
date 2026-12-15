// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   PhantomMeat.java (62 lines):
//
//   * the instance initializer's data (:36-39): energy = Hunger.STARVING;
//   * value() (:47-49): 30 * quantity;
//   * effect() (:51-59) in Java order: Barkskin is applied first (fully
//     ported), then Invisibility, the HP quarter-heal, the sprite status text
//     and PotionOfHealing.cure. Invisibility needs Buff::affect with a
//     Ref<Char> and the status text needs HeroSprite, so the method refuses
//     loudly there (see the .cpp); the later portable steps stay written out
//     in Java order.
//
// LOUD STUB: satisfy() (:41-45) starts with Food's real challenge divisor and
// then calls effect().
//
// ASSETS: image = ItemSpriteSheet.PHANTOM_MEAT (:37) is an unported asset id,
// so the field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: PhantomMeat adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class PhantomMeat : public Food {
public:
	const char* javaClassName() const override;

	// Java (:36-39): the instance initializer.
	PhantomMeat();
	~PhantomMeat() override = default;

	// Java (:41-45). The effect() call is a partial loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:47-49).
	int value() override;

	// Java (:51-59): public static void effect(Hero hero).
	static void effect(actors::hero::Hero* hero);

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
