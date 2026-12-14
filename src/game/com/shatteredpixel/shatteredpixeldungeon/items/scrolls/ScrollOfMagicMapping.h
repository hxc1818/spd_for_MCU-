// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfMagicMapping (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfMagicMapping.java (96 lines)
// for the headless item core:
//
//   * the instance initializer (:38-40): only `icon` is set, an unported
//     asset id, so nothing survives (bones keeps Java's default false);
//   * doRead() (:42-86): the whole map-reveal loop is real -- mapped[] is set
//     for every discoverable cell and every secret tile in it is discovered
//     through Level::discover(). The unported tail is listed below;
//   * value() (:88-91): 40 * quantity once known, Scroll's price otherwise;
//   * discover(int) (:93-95): LOUD STUB, it is pure particle VFX.
//
// JAVA CHAIN: ScrollOfMagicMapping extends Scroll directly (NOT
// InventoryScroll, unlike ScrollOfIdentify/RemoveCurse/Upgrade), so
// messageClass()/isInstanceOf() model
// ScrollOfMagicMapping -> Scroll -> Item -> Object exactly.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * doRead()'s detach(curUser.belongings.backpack) (:45) -- Belongings keeps
//     its backpack as a plain item list and has no Backpack Bag, so there is
//     no container to detach from and the scroll is not consumed. The sibling
//     scrolls document the same Bag limitation.
//   * GameScene.discoverTile()/updateFog() (:65, :73), GLog (:75), Sample and
//     SpellSprite (:77-81) -- tilemap/fog rendering, the message log and
//     audio. They are skipped headless; readAnimation() refuses loudly when a
//     real sprite exists (the ScrollOfUpgrade VFX convention).
//   * readAnimation() (:85) -- Scroll's loud stub (Invisibility.dispel,
//     HeroSprite, Catalog, Talent), reached only with a real sprite.
//
// identify() (:83) IS real: it is Item's no-arg final form, qualified because
// Scroll overrides identify(boolean).
//
// BUNDLE: ScrollOfMagicMapping adds no save keys (Item's format is the whole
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

class ScrollOfMagicMapping : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:38-40).
	ScrollOfMagicMapping();
	~ScrollOfMagicMapping() override = default;

	// Java (:42-86). The map-reveal loop is real; the rendering/audio tail is
	// documented above.
	void doRead() override;

	// Java (:88-91).
	int value() override;

	// Java (:93-95). LOUD STUB: CellEmitter and Speck particles are unported.
	static void discover(int cell);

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
