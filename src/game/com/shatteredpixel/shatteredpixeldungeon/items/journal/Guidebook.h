// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// Guidebook (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/journal/
//   Guidebook.java (80 lines):
//
//   * the instance initialiser (:41-43) -- image only, an unported asset id;
//   * isUpgradable() (:70-73) = false and isIdentified() (:75-78) = true.
//
// LOUD STUB: doPickUp(Hero, int) (:45-68) is entirely UI/journal state: it
// marks seven guide pages found, calls GameScene.pickUpJournal, wipes and
// writes the GameLog, reads SPDSettings/KeyBindings and plays Sample. None of
// those classes is ported, so it aborts naming them.
//
// ASSETS: image = ItemSpriteSheet.MASTERY is not reproducible; image_ keeps
// Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

class Guidebook : public Item {
public:
	Guidebook();

	// Java (:45-68): final in Java.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override final;
	// C++ hides the one-argument base overload; Java keeps both.
	using Item::doPickUp;

	// Java (:70-73).
	bool isUpgradable() override;

	// Java (:75-78).
	bool isIdentified() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
