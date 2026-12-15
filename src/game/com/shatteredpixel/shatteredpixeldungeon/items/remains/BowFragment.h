// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BowFragment (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   BowFragment.java (78 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:45-77), the Huntress remains:
//
//   * shuffle the nine neighbouring cells (PathFinder.NEIGHBOURS9);
//   * turn EMPTY/EMBERS/EMPTY_DECO cells into GRASS;
//   * keep only the last five shuffled cells and turn any
//     EMPTY/EMPTY_DECO/EMBERS/GRASS/FURROWED_GRASS cell without a plant into
//     HIGH_GRASS;
//   * Dungeon.observe() and the plant sound.
//
// PORTED: the whole terrain manipulation, through the real Level::set,
// GameScene::updateMap, PathFinder::NEIGHBOURS9, Random::shuffle and the real
// plants map. Dungeon.observe() is called faithfully; it is a loud stub until
// the Hero/FARSIGHT work lands (Dungeon.h documents the test seam).
// SKIPPED (presentation only, documented): CellEmitter bursts of
// LeafParticle.LEVEL_SPECIFIC and the plant sound -- neither changes state.
//
// ASSETS: image = ItemSpriteSheet.BOW_FRAGMENT is not reproducible; image_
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

class BowFragment : public RemainsItem {
public:
	BowFragment();

	// Java (:45-77).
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
