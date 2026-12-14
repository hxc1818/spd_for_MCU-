// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Gold
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/Gold.java
//   (95 lines)
//
// PORTED: the stackable identity, the two constructors (Java's no-arg one is
// `this(1)`), actions() (empty, Java returns a fresh empty list), the
// isUpgradable()/isIdentified() answers and random(), which rolls the
// depth-scaled quantity with the real Random.IntRange.
//
// LOUD STUB: doPickUp(Hero, int) (:60-77). Its first statements are
// Catalog.setSeen and Statistics.itemTypesDiscovered.add -- the same
// cataloguing pair Item::collect refuses -- and the rest needs Badges,
// GameScene.pickUp, the hero sprite with FloatingText and Sample. The gold
// counters it would change (Dungeon.gold, Statistics.goldCollected) are
// therefore not updated by this build; the stub aborts instead of silently
// pocketing half of the pickup.
//
// ASSETS: `image = ItemSpriteSheet.GOLD` is an unported asset id; image_ keeps
// its base default (the Dagger policy).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Gold : public Item {
public:
	const char* javaClassName() const override;

	// Java (:46-52). The int constructor is Java's only real one; the no-arg
	// constructor delegates with value 1.
	Gold();
	explicit Gold(int32_t value);
	~Gold() override = default;

	// Java (:55-57): an empty list -- gold cannot be dropped or thrown.
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:60-77). LOUD STUB -- see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:80-82) / (:85-87).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:90-93): quantity = Random.IntRange(30 + depth*10, 60 + depth*20).
	Item& random() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
