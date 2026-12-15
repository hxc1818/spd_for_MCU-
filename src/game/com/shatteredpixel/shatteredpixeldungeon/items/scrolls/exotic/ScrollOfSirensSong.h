// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfSirensSong (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfSirensSong.java (121 lines) for the headless item core:
//
//   * doRead() (:47-58): the identify-on-first-use head, then the cell
//     selector;
//   * the targeter's onSelect(Integer) (:62-120): the null/cancel rules, the
//     Actor.findChar() target pick (non-allied Mob), the Charm affliction of
//     every other non-allied mob in the hero's FOV, the Enthralled-or-Charm
//     target outcome, and the identifiedByUse bookkeeping. It is ported as
//     onCellSelected(), with std::optional<int32_t> for Java's nullable
//     Integer;
//   * Enthralled (:125-140), the nested AllyBuff: NEGATIVE + announced,
//     BuffIndicator.HEART, and the heart sprite effect (a loud refusal when a
//     real sprite exists).
//   * the instance initializer (:44-46) only sets the icon.
//
// THE CELL SELECTOR: GameScene.selectCell(targeter) is the UI call the port
// cannot make. setSelectCellHookForTest() installs a hook that receives the
// scroll instead (the InventoryScroll pattern); without a hook selectCell()
// refuses loudly.
//
// LOUD REFUSALS (each names its dependency):
//   * Enthralled::fx() with a real sprite (CharSprite.State);
//   * AllyBuff::affectAndLoot() -- the ported base refuses (loot, Badges,
//     Bestiary, Exp), so enthralling a non-immune target refuses there;
//   * the VFX/audio calls (Speck hearts, Sample) are skipped, never faked.
//
// BUNDLE: Enthralled saves Buff's keys; ScrollOfSirensSong adds none.
#pragma once

#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfSirensSong : public ExoticScroll {
public:
	// Java: public static class Enthralled extends AllyBuff (:125).
	class Enthralled;

	const char* javaClassName() const override;

	ScrollOfSirensSong();
	~ScrollOfSirensSong() override = default;

	// Java (:47-58).
	void doRead() override;

	// Java targeter.onSelect (:62-120), as a plain method. A nullopt cell is
	// Java's null Integer.
	void onCellSelected(std::optional<int32_t> cell);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Test seam: installed hook receives the scroll instead of CellSelector.
	typedef void (*SelectCellHook)(ScrollOfSirensSong&);
	static void setSelectCellHookForTest(SelectCellHook hook);

protected:
	// Java (:42): protected static boolean identifiedByUse = false;
	static bool identifiedByUse;

private:
	// Java: GameScene.selectCell(targeter). The hook replaces the UI.
	void selectCell();

	static SelectCellHook selectCellHook;
};

// Defined out of line (docs/HANDOVER.md's nested-class rule).
class ScrollOfSirensSong::Enthralled : public actors::buffs::AllyBuff {
public:
	// Java's instance initializer (:127-130): NEGATIVE + announced.
	Enthralled();

	// Java (:132-137). LOUD REFUSAL with a real sprite.
	void fx(bool on) override;

	// Java (:139-141).
	int32_t icon() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
