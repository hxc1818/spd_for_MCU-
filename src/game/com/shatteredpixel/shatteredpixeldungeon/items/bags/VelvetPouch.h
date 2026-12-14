// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bags/
//   VelvetPouch.java (56 lines)
//
// PORTED: the Bag subclass identity, canHold() for Plant.Seed, capacity() = 19
// and value() = 30. The save format and the AC_OPEN behaviour are Bag's.
//
// NOT PORTED: Java's canHold also accepts Runestone, GooBlob and MetalShard;
// none of those item families is ported yet, so only the Plant.Seed branch
// exists. When they land, add their isInstanceOf checks to
// VelvetPouch::canHold (the Java expression is an OR over all four).
//
// ASSETS: `image = ItemSpriteSheet.POUCH` is an unported asset id; image_ keeps
// its base default (the Dagger policy).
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

class VelvetPouch : public Bag {
public:
	VelvetPouch();
	~VelvetPouch() override = default;

	// Java (:47-49).
	int32_t capacity() override;

	// Java (:37-45).
	bool canHold(Item* item) override;

	// Java (:51-54).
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
