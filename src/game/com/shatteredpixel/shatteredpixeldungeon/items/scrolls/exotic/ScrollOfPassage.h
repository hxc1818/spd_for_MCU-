// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPassage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfPassage.java (55 lines):
//
//   * doRead() (:40-59): identify + readAnimation, then the
//     Dungeon.interfloorTeleportAllowed() gate. When the gate is closed
//     (locked boss level, Mining/Vault level, or the hero carries the Amulet)
//     Java logs ScrollOfTeleportation's "no_tele" and returns -- fully
//     representable, and the only headless-safe branch.
//   * the return-depth arithmetic
//       Math.max(1, depth - 1 - (depth - 2) % 5)
//     is computed with Java's int remainder exactly.
//
// THE TRANSITION IS A LOUD REFUSAL: when the gate is open, Java calls
// Level.beforeTransition() (itself a loud stub here), fills InterlevelScene's
// static RETURN fields and calls Game.switchScene(InterlevelScene.class).
// InterlevelScene and Game::switchScene are not ported, so the port computes
// the depth and then refuses, naming all three dependencies. It never
// pretends the level changed.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), GLog (message log), readAnimation() (Scroll's loud stub,
// only with a real sprite).
//
// BUNDLE: ScrollOfPassage adds no save keys.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfPassage : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfPassage();
	~ScrollOfPassage() override = default;

	// Java (:40-59).
	void doRead() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
