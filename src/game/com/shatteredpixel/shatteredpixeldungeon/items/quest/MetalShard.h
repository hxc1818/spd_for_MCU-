// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// MetalShard (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   MetalShard.java (53 lines)
//
// PORTED: the stackable quest-item identity, isUpgradable() = false,
// isIdentified() = true, value() = quantity*50 and energyVal() = quantity*3.
//
// ASSETS: `image = ItemSpriteSheet.SHARD` is an unported asset id; image_
// keeps Item's default of 0 (the Gold/Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class MetalShard : public Item {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:29-32).
	MetalShard();
	~MetalShard() override = default;

	// Java (:34-37).
	bool isUpgradable() override;

	// Java (:39-42).
	bool isIdentified() override;

	// Java (:44-47) / (:49-52).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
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
