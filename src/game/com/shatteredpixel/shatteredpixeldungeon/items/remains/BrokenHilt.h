// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BrokenHilt (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   BrokenHilt.java (42 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:37-41):
//
//     Buff.affect(hero, PhysicalEmpower.class).set(Math.max(2, hero.lvl/3), 2);
//     Sample.INSTANCE.play(Assets.Sounds.UNLOCK);
//
// PORTED: the PhysicalEmpower offer -- Math.max(2, hero.lvl/3) damage for 2
// hits -- through the real PhysicalEmpower buff and the real Hero level.
// SKIPPED (presentation only, documented): the unlock sound; Assets.Sounds
// and its id are unported.
//
// ASSETS: image = ItemSpriteSheet.BROKEN_HILT is not reproducible; image_
// keeps Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

class BrokenHilt : public RemainsItem {
public:
	BrokenHilt();

	// Java (:37-41).
	void doEffect(actors::hero::Hero* hero) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
