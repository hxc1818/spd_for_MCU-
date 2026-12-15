// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRetribution (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfRetribution.java (88 lines):
//
//   * doRead() (:45-82): a magical blast whose power scales with the reader's
//     missing HP, damaging every mob in the hero's field of view and blinding
//     survivors, then weakening and blinding the reader, observing the level
//     and identifying the scroll;
//   * value() (:85-87): 40 * quantity once known, Scroll's price otherwise.
//
// The damage arithmetic is Java's exactly:
//   hpPercent = (HT - HP) / (float)HT;  power = min(4f, 4.45f * hpPercent);
//   mob.damage(round(mob.HT / 10f + mob.HP * power * 0.225f), this).
//
// NOT PORTED (no headless state):
//   * detach(curUser.belongings.backpack) -- Item::detach ends in the loud
//     detachAll() stub (the sibling scrolls document the same limitation), so
//     the scroll is not consumed.
//   * GameScene.flash(), Sample audio and readAnimation() -- rendering and
//     audio (readAnimation is Scroll's loud stub, called only when a real
//     sprite exists).
//   * GLog.i(Messages.get(this, "blast")) -- the message log.
//
// BUNDLE: ScrollOfRetribution adds no save keys (Item's format is the whole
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

class ScrollOfRetribution : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:45-82).
	void doRead() override;

	// Java (:85-87).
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
