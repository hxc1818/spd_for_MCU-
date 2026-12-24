// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfDragonsBreath (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfDragonsBreath.java (200 lines)
//
// PORTED:
//   * drink(Hero) (:63-73) and the cell selector: identify() when unknown,
//     detach(backpack), identifiedByUse, then GameScene.selectCell();
//   * the targeter's onSelect(Integer) state machine (:84-215) as
//     onCellSelected(): the showingWindow/potionAlreadyUsed guards, the
//     null-cell confirmation window (WndOptions is ported), the prelude
//     (detach, busy, DRINK sound), and breathe();
//   * breathe(Hero, int cell) (:110-190), the selector callback's cone effect:
//     the Ballistica/ConeAOE scan, door opening, Fire seeding (5 per cell,
//     plus flammable side-neighbours of short-range cells), Burning reignite
//     and Cripple prolong(5f) on every char in the cone, then spendAndNext and
//     Talent.onPotionUsed (Catalog is unported and skipped).
//
// NOT PORTED -- skipped, never faked (see the .cpp):
//   * the icon (:57) -- an unported asset id;
//   * MagicMissile VFX, Sample, sprite.operate/zap, Catalog (:99-110, :126-131,
//     :184-189) -- audio/VFX/UI/statistics only.
//
// BUNDLE: PotionOfDragonsBreath adds no save keys (Item's format is the whole
// item).
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfDragonsBreath : public ExoticPotion {
public:
	PotionOfDragonsBreath();
	const char* javaClassName() const override;

	// Java (:110-190): the cell selector's onSelect body, minus the VFX/UI
	// tails. Kept public so the cone effect is reachable without a live
	// selector.
	void breathe(actors::hero::Hero& hero, int32_t cell);

	// Java targeter.onSelect (:84-215). A nullopt cell is Java's null
	// Integer.
	void onCellSelected(std::optional<int32_t> cell);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:63-73). The real cell selector flow.
	void drink(actors::hero::Hero* hero) override;

	// Java: GameScene.selectCell(targeter).
	void selectCell();

	// Java: protected static boolean identifiedByUse = false; (:60).
	static bool identifiedByUse;

private:
	// Java targeter's own fields (:80-81): they live on the per-instance
	// anonymous listener in Java and on the per-instance potion here.
	bool showingWindow_ = false;
	bool potionAlreadyUsed_ = false;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
