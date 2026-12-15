// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   MysteryMeat.java (93 lines):
//
//   * the instance initializer's data (:39-42): energy = Hunger.HUNGRY/2;
//   * value() (:50-52): 5 * quantity;
//   * the nested PlaceHolder (:76-92): isSimilar() accepts the whole raw-meat
//     family (via the -fno-rtti isInstanceOf seam) and info() is the empty
//     string -- both fully portable. JVM binary name ...MysteryMeat$PlaceHolder.
//
// LOUD STUB: satisfy() (:44-48) starts with Food's real challenge divisor and
// then calls effect(). effect() (:54-74) draws Random.Int(5) and applies a
// random debuff, but every case also logs through GLog and touches sprites
// (and the buffs need a Ref<Char>), so each case refuses loudly after the
// draw. The draw itself is preserved so the RNG sequence matches Java.
//
// ASSETS: image = ItemSpriteSheet.MEAT (:40) is an unported asset id, so the
// field keeps Food's base default (the Dagger pilot's policy).
//
// BUNDLE: MysteryMeat adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class MysteryMeat : public Food {
public:
	const char* javaClassName() const override;

	// Java (:39-42): the instance initializer.
	MysteryMeat();
	~MysteryMeat() override = default;

	// Java (:44-48). The effect() call is a loud stub.
	void satisfy(actors::hero::Hero* hero) override;

	// Java (:50-52).
	int value() override;

	// Java (:54-74): public static void effect(Hero hero).
	static void effect(actors::hero::Hero* hero);

	// Java (:76-92): public static class PlaceHolder extends MysteryMeat.
	// Declared here and defined after the enclosing class, the way
	// Potion::PlaceHolder is: C++ cannot derive a nested class from its
	// still-incomplete enclosing class.
	class PlaceHolder;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

class MysteryMeat::PlaceHolder : public MysteryMeat {
public:
	// Java (:78-80): the initializer only assigns the unported sprite id.
	PlaceHolder();
	~PlaceHolder() override = default;

	// Java (:82-86).
	bool isSimilar(const Item& item) const override;

	// Java (:88-91): returns "".
	spd::String info() override;

	const char* javaClassName() const override;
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
