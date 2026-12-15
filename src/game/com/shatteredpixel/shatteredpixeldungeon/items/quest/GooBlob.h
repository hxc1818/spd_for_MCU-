// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// GooBlob (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   GooBlob.java (53 lines)
//
// PORTED: the stackable quest-item identity, isUpgradable() = false,
// isIdentified() = true, value() = quantity*30 and energyVal() = quantity*3.
//
// ASSETS: `image = ItemSpriteSheet.BLOB` is an unported asset id; image_ keeps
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

class GooBlob : public Item {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:29-32).
	GooBlob();
	~GooBlob() override = default;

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
