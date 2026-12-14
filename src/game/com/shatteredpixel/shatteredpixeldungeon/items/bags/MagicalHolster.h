// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bags/
//   MagicalHolster.java (87 lines)
//
// PORTED: the Bag subclass identity, canHold() for Wand and MissileWeapon,
// capacity() = 19, value() = 60, and the wand/missile bookkeeping in both
// collect() and onDetach() (Wand::charge(owner, HOLSTER_SCALE_FACTOR),
// Wand::stopCharging() and MissileWeapon::holster). HOLSTER_SCALE_FACTOR =
// 0.85f is defined here because collect() uses it.
//
// REDUCTION: Bag::collect still returns false until Item::collect lands
// (Bag.h), so collect()'s contents loop cannot run yet; the override keeps
// Java's exact structure for when it does.
//
// NOT PORTED: Java's canHold also accepts Bomb; items.bombs.Bomb is not ported
// yet (there is no items/bombs subtree), so only the Wand and MissileWeapon
// branches exist. When it lands, add its isInstanceOf check to
// MagicalHolster::canHold (the Java expression is an OR over all three).
//
// HOLSTER_DURABILITY_FACTOR = 1.2f is not defined on this class: its only C++
// user is MissileWeapon::durabilityPerUse(), which keeps its own file-local
// copy in MissileWeapon.cpp so that translation unit does not depend on this
// header.
//
// ASSETS: `image = ItemSpriteSheet.HOLSTER` is an unported asset id; image_
// keeps its base default (the Dagger policy).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

class MagicalHolster : public Bag {
public:
	// Java (:36): the wand charge scale, used by collect().
	static constexpr float HOLSTER_SCALE_FACTOR = 0.85f;

	MagicalHolster();
	~MagicalHolster() override = default;

	// Java (:39-46).
	bool canHold(Item* item) override;

	// Java (:48-50).
	int32_t capacity() override;

	// Java (:52-68). See the REDUCTION note above.
	bool collect(Bag* container) override;

	// Java (:70-80).
	void onDetach() override;

	// Java (:82-85).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
