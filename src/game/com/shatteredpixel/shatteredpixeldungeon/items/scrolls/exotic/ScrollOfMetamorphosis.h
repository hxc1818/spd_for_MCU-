// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfMetamorphosis (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfMetamorphosis.java (234 lines) for the headless item core:
//
//   * the instance initializer (:55-60): talentFactor = 2f is real; icon is an
//     unported asset id;
//   * doRead() (:64-74): the identify-on-first-use head, then the choose
//     window;
//   * onMetamorph(Talent, Talent) (:76-90): the scroll branch (readAnimation
//     guarded by a real sprite), the VFX skip, and the real
//     Dungeon.hero.hasTalent() -> Talent.onTalentUpgraded() tail;
//   * confirmCancelation()'s WndOptions switch as onCancelSelected()
//     (:92-120): index 0 spends the read turn and clears identifiedByUse,
//     index 1 does nothing.
//
// THE CHOOSE WINDOW: GameScene.show(new WndMetamorphChoose()) is UI (Window,
// IconTitle, RenderedTextBlock, TalentsPane, TalentButton). setChooseHook
// ForTest() installs a hook that receives the scroll instead (the
// InventoryScroll pattern); without a hook doRead() refuses loudly. The
// WndMetamorphChoose/WndMetamorphReplace classes themselves are not ported:
// they are UI windows, never Bundlables and never in the registry.
//
// confirmCancelation() is a LOUD REFUSAL (GameScene.show + WndOptions).
// curItem = detach(curUser.belongings.backpack) is skipped: no Backpack Bag
// (the sibling scrolls' policy).
//
// BUNDLE: ScrollOfMetamorphosis adds no save keys.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
// Talent is a scoped enum with an explicit int32_t base (Talent.h); the
// forward declaration lets this header name it without the whole table.
enum class Talent : int32_t;
}  // namespace hero
}  // namespace actors

namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfMetamorphosis : public ExoticScroll {
public:
	const char* javaClassName() const override;

	// Java (:55-60).
	ScrollOfMetamorphosis();
	~ScrollOfMetamorphosis() override = default;

	// Java (:64-74).
	void doRead() override;

	// Java (:76-90).
	static void onMetamorph(actors::hero::Talent oldTalent,
	                        actors::hero::Talent newTalent);

	// Java (:92-120). The window parameter is reduced away (UI unported).
	void confirmCancelation(bool byID);
	// Java WndOptions.onSelect (:104-114).
	void onCancelSelected(int32_t index);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Test seam: installed hook receives the scroll instead of the window.
	typedef void (*ChooseHook)(ScrollOfMetamorphosis&);
	static void setChooseHookForTest(ChooseHook hook);

protected:
	// Java (:62): protected static boolean identifiedByUse = false;
	static bool identifiedByUse;

private:
	static ChooseHook chooseHook;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
