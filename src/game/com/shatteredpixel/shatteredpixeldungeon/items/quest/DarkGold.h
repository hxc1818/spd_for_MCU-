// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   DarkGold.java (40 lines)
//
// PORTED: the stackable/unique identity (:29-34), isUpgradable() = false and
// isIdentified() = true (:36-44).
//
// ASSETS: `image = ItemSpriteSheet.ORE` is an unported asset id; image_ keeps
// Item's default of 0 (the Gold/Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class DarkGold : public Item {
public:
	DarkGold();
	~DarkGold() override = default;

	// Java (:36-39) / (:41-44).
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
