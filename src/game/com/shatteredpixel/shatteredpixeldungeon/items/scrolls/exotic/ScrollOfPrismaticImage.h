// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPrismaticImage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfPrismaticImage.java (66 lines):
//
//   * doRead() (:43-71): first heal every PrismaticImage mob in
//     Dungeon.level.mobs to full HP; if none was found, the Stasis ally is
//     checked the same way; if still none, the reader gets a PrismaticGuard
//     buff. Then identify + readAnimation.
//   * the instance initializer (:38-40) only sets the icon, an unported
//     asset id.
//
// THE HEAL LOOP IS REAL, BUT UNREACHABLE TODAY: the PrismaticImage mob is not
// ported, so no mob can answer isInstanceOf() for it (an unported class is
// never an object's runtime class). The loop keeps Java's exact-name check.
//
// THE TAIL IS A LOUD REFUSAL: PrismaticGuard, Stasis.getStasisAlly() and the
// PrismaticImage mob are all unported, so when no image was found the port
// refuses, naming all three, instead of silently creating nothing. In this
// build that is every read.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), sprite.showStatusWithIcon (VFX), Sample (audio),
// readAnimation() (Scroll's loud stub, only with a real sprite).
//
// BUNDLE: ScrollOfPrismaticImage adds no save keys.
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

class ScrollOfPrismaticImage : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfPrismaticImage();
	~ScrollOfPrismaticImage() override = default;

	// Java (:43-71).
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
