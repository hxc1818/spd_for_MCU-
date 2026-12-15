// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Berry
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   Berry.java (73 lines):
//
//   * the instance initializer's data (:35-40): energy = Hunger.HUNGRY/3 and
//     bones = false;
//   * eatingTime() (:42-54): the talent table is ported, so a hero with any
//     of the six meal talents eats in 0 turns instead of 1. Dungeon.hero is
//     null in this build; like Food::eatingTime, the port takes the
//     no-talent branch when there is no hero;
//   * value() (:66-69): 5 * quantity;
//   * the nested SeedCounter (:71) -- a CounterBuff whose only initializer
//     state is revivePersists = true, so it is fully portable (JVM binary
//     name ...Berry$SeedCounter).
//
// LOUD STUB: satisfy() (:56-64) starts with Food's real challenge divisor,
// then counts SeedCounter instances and drops a seed at 2. The count and drop
// need Buff::count with a Ref<Char> (only the raw Hero borrow exists here),
// Generator and Dungeon.level.drop; the base call already aborts.
//
// ASSETS: image = ItemSpriteSheet.BERRY (:36) is an unported asset id, so the
// field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: Berry adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class Berry : public Food {
public:
	const char* javaClassName() const override;

	// Java (:35-40): the instance initializer.
	Berry();
	~Berry() override = default;

	// Java (:42-54).
	float eatingTime() override;

	// Java (:56-64). The seed-drop tail is a loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:66-69).
	int value() override;

	// Java (:71): public static class SeedCounter extends CounterBuff.
	class SeedCounter : public actors::buffs::CounterBuff {
	public:
		// Java (:71): { revivePersists = true; }.
		SeedCounter();
		~SeedCounter() override = default;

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
