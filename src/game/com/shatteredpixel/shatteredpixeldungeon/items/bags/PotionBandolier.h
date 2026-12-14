// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bags/
//   PotionBandolier.java (54 lines)
//
// PORTED: the Bag subclass identity, capacity() = 19, value() = 40 and
// canHold() for Potion and Waterskin (Java's first two instanceof branches).
// The save format and the AC_OPEN behaviour are Bag's.
//
// NOT PORTED: Java's canHold also accepts LiquidMetal, which is not ported yet,
// so only the Potion and Waterskin branches exist. When it lands, add its
// isInstanceOf check to PotionBandolier::canHold (the Java expression is an OR
// over all three).
//
// ASSETS: `image = ItemSpriteSheet.BANDOLIER` is an unported asset id; image_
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

class PotionBandolier : public Bag {
public:
	PotionBandolier();
	~PotionBandolier() override = default;

	// Java (:45-47).
	int32_t capacity() override;

	// Java (:36-43).
	bool canHold(Item* item) override;

	// Java (:49-52).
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
