// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   Embers.java (44 lines)
//
// PORTED: the unique identity (:28-33), isUpgradable() = false and
// isIdentified() = true (:35-43).
//
// NOT PORTED: glowing() (:45-48) returns ItemSprite.Glowing, which belongs to
// the sprite layer Item.h does not model at all (the BrokenSeal policy).
//
// ASSETS: `image = ItemSpriteSheet.EMBER` is an unported asset id; image_
// keeps Item's default of 0.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class Embers : public Item {
public:
	Embers();
	~Embers() override = default;

	// Java (:35-38) / (:40-43).
	bool isUpgradable() override;
	bool isIdentified() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
