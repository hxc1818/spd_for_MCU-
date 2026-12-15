// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   FrozenCarpaccio.java (81 lines):
//
//   * the instance initializer's data (:39-42): energy = Hunger.HUNGRY/2;
//   * value() (:50-52): 10 * quantity;
//   * the static cook(MysteryMeat) helper (:76-80): constructs and copies the
//     ingredient's quantity, fully portable.
//
// LOUD STUBS:
//   * satisfy() (:44-48) starts with Food's real challenge divisor and then
//     calls effect();
//   * effect() (:54-74) draws Random.Int(5) and applies one of four random
//     benefits. The draw is preserved exactly, but every case logs through
//     GLog and touches sprites (and some need buffs via a Ref<Char>), so each
//     case refuses loudly with its own dependency list.
//
// ASSETS: image = ItemSpriteSheet.CARPACCIO (:40) is an unported asset id, so
// the field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: FrozenCarpaccio adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class MysteryMeat;

class FrozenCarpaccio : public Food {
public:
	const char* javaClassName() const override;

	// Java (:39-42): the instance initializer.
	FrozenCarpaccio();
	~FrozenCarpaccio() override = default;

	// Java (:44-48). The effect() call is a loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:50-52).
	int value() override;

	// Java (:54-74): public static void effect(Hero hero).
	static void effect(actors::hero::Hero* hero);

	// Java (:76-80).
	static spd::Ref<Food> cook(const MysteryMeat& ingredient);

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
