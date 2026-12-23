// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   Pasty.java (243 lines):
//
//   * the instance initializer's data (:47-53): energy = Hunger.STARVING and
//     bones = true;
//   * value() (:226-229): 20 * quantity;
//   * the nested FishLeftover (:231-242): energy = Hunger.HUNGRY/2 and
//     value() = 10 * quantity, fully portable (JVM binary name
//     ...Pasty$FishLeftover).
//
// HOLIDAYS: Holiday is ported (utils/Holiday.h). Its uses in Pasty are
//   * reset() (:55-90) and eatSFX() (:92-101), which select sprite ids and
//     sound assets -- not reproducible, so the port keeps Food's defaults
//     (the Dagger policy);
//   * name()/desc() (:174-224) and satisfy() (:103-172), ported branch for
//     branch. satisfy()'s WINTER_HOLIDAYS branch still refuses:
//     Belongings::charge(float) is not in the ported Belongings.
//
// BUNDLE: Pasty adds no save keys (Item's format is the whole item). The
// Holiday-based sprite/name are not saved state in Java either.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class Pasty : public Food {
public:
	const char* javaClassName() const override;

	// Java (:47-53): the instance initializer.
	Pasty();
	~Pasty() override = default;

	// Java (:55-90). Holiday only picks sprite ids (unported assets); the
	// port keeps Food's base behaviour.
	void reset() override;

	// Java (:92-101). Holiday only picks sound assets; the port keeps Food's
	// base behaviour.
	void eatSFX() override;

	// Java (:103-172). WINTER_HOLIDAYS refuses (Belongings::charge).
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:174-224).
	spd::String name() override;
	spd::String desc() override;

	// Java (:226-229).
	int value() override;

	// Java (:231-242): public static class FishLeftover extends Food.
	class FishLeftover : public Food {
	public:
		// Java (:233-236): the instance initializer.
		FishLeftover();
		~FishLeftover() override = default;

		// Java (:238-241).
		int value() override;

		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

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
