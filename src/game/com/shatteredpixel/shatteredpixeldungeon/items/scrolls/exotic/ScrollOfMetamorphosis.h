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
//     (:92-120): index 0 spends the read turn, clears identifiedByUse and
//     hides the choose window, index 1 does nothing.
//
// THE CHOOSE WINDOW: doRead() shows the real WndMetamorphChoose
// (windows/WndMetamorphChoose.*, which hosts WndMetamorphReplace too).
// setChooseHookForTest() still installs a hook that receives the scroll
// instead (the InventoryScroll pattern).
//
// PORT NOTES / SEAMS
//   * curItem = detach(curUser.belongings.backpack) in doRead() is skipped,
//     like the sibling scrolls (WndMetamorphReplace keeps its own Java detach).
//   * The talent buttons inside the windows go through TalentButton, whose
//     METAMORPH_CHOOSE/METAMORPH_REPLACE click branches are still TODO there
//     (TalentButton.* is outside this lane's files).
//   * currentItem()/currentUser()/identifiedByUseNow()/clearIdentifiedByUse()
//     below are port-only: the standalone windows are Java's nested classes
//     and read Item's protected statics plus the protected identifiedByUse
//     directly.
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
class Hero;
// Talent is a scoped enum with an explicit int32_t base (Talent.h); the
// forward declaration lets this header name it without the whole table.
enum class Talent : int32_t;
}  // namespace hero
}  // namespace actors

namespace ui {
class Window;
}  // namespace ui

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

	// Java (:92-120). `chooseWindow` is Java's Window parameter (may be
	// null); its hide() is run by onCancelSelected(0, chooseWindow).
	void confirmCancelation(ui::Window* chooseWindow, bool byID);
	// Java WndOptions.onSelect (:104-114). The default keeps the older
	// callers/tests that have no choose window to hide.
	void onCancelSelected(int32_t index, ui::Window* chooseWindow = nullptr);

	// Port-only accessors for the standalone windows: Java's nested classes
	// read Item's protected static curItem/curUser and the protected
	// identifiedByUse directly.
	static spd::Ref<Item> currentItem();
	static actors::hero::Hero* currentUser();
	static bool identifiedByUseNow();
	static void clearIdentifiedByUse();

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
