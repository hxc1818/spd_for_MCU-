// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfMirrorImage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfMirrorImage.java (99 lines)
// for the headless item core:
//
//   * the instance initializer (:41-43): only icon, an unported asset id, so
//     no field changes (bones keeps Java's default false, like most scrolls);
//   * spawnImages(Hero, int) (:62-64) and spawnImages(Hero, int, int)
//     (:66-93): the respawn-point scan -- Actor.findChar() plus
//     Dungeon.level.passable[] over PathFinder.NEIGHBOURS9 -- and the
//     `nImages > 0 && !respawnPoints.isEmpty()` loop: each iteration creates a
//     MirrorImage, duplicates the hero into it, adds it to the scene and
//     teleports it (all ported);
//   * value() (:95-98): 30 * quantity once known, Scroll's price otherwise.
//
// WHAT IS NOT PORTED:
//   * the sprite/particle halves (GameScene.discoverTile, the Identification
//     effect, Sample audio) -- rendering only, skipped like the other
//     visual-only calls.
//
// doRead() (:47-60) is real: detach(curUser.belongings.backpack), the
// spawnImages() call with its GLog line, identify() and readAnimation().
//
// BUNDLE: ScrollOfMirrorImage adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfMirrorImage : public Scroll {
public:
	// Java (:45): private static final int NIMAGES = 2. Public here so callers
	// and tests can name it (the same rule Scroll::TIME_TO_READ follows).
	static constexpr int NIMAGES = 2;

	const char* javaClassName() const override;

	// Java (:41-43).
	ScrollOfMirrorImage();
	~ScrollOfMirrorImage() override = default;

	// Java (:62-64).
	static int spawnImages(actors::hero::Hero* hero, int nImages);

	// Java (:66-93). Returns the number of images spawned; with no free
	// neighbouring cell it is 0, otherwise the MirrorImage spawn is a loud
	// stub.
	static int spawnImages(actors::hero::Hero* hero, int pos, int nImages);

	// Java (:47-60). PARTIAL: identifies the scroll, but the backpack detach,
	// GLog, Sample and readAnimation are unported (see the header note).
	void doRead() override;

	// Java (:95-98).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
