// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic
// .ScrollOfMetamorphosis$WndMetamorphReplace (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfMetamorphosis.java (:174-282).
//
// WHAT THIS IS: the second half of the Scroll of Metamorphosis flow. Given the
// talent the player picked in WndMetamorphChoose, it collects one candidate
// replacement from every hero class's talents at the same tier (skipping
// talents the hero already has, and the class that owns the replaced talent)
// and shows them in a TalentTierPane. Picking one rewrites the hero's talent
// maps -- that click lives in TalentButton, see the seam below.
//
// PORT NOTES / SEAMS
//   * Java nests this window inside ScrollOfMetamorphosis; the port keeps it
//     as a windows/ class (the Wave 58 lane B brief). curItem/curUser/
//     identifiedByUse are read through ScrollOfMetamorphosis's accessors.
//   * Java's `Talent replacing` is null before a constructor runs; C++ has no
//     null enum, so HEARTY_MEAL is the placeholder (the PowerOfMany.h
//     convention). It is only read while INSTANCE is non-null, i.e. after the
//     main constructor set it.
//   * INSTANCE is a raw borrow (Java's static field is a plain reference); it
//     is cleared by hide() and the destructor so it can never dangle.
//   * RESTORE STATE: Java's no-arg constructor reads INSTANCE, but the port
//     destroys the original window with its scene before
//     PixelScene::restoreWindows() runs (which clears INSTANCE). The
//     (talent, tier) constructor therefore snapshots replacing/tier/
//     replaceOptions into port-only static saved state; the no-arg
//     constructor prefers INSTANCE (Java's path) and falls back to the
//     snapshot. clearSaved() drops the snapshot (hide() does it too).
//   * The click that applies a replacement is TalentButton::onClick's
//     METAMORPH_REPLACE branch.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public static class WndMetamorphReplace extends Window (:174).
class WndMetamorphReplace : public ui::Window {
public:
	// Java: public static WndMetamorphReplace INSTANCE; (:176)
	static WndMetamorphReplace* INSTANCE;

	// Java: public Talent replacing; public int tier;
	// LinkedHashMap<Talent, Integer> replaceOptions; (:178-180)
	actors::hero::Talent replacing = actors::hero::Talent::HEARTY_MEAL;
	int32_t tier = 0;
	spd::LinkedHashMap<actors::hero::Talent, int32_t> replaceOptions;

	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key). The
	// class is nested in ScrollOfMetamorphosis in Java.
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	    "ScrollOfMetamorphosis$WndMetamorphReplace";

	// Java's no-arg constructor for PixelScene.restoreWindows (:183-195).
	WndMetamorphReplace();
	// Java (:197-237).
	WndMetamorphReplace(actors::hero::Talent replacing, int32_t tier);
	~WndMetamorphReplace() override;

	// Java (:266-272). Port note: INSTANCE is cleared before the base hide()
	// because hiding may destroy this window.
	void hide() override;

	// Java (:274-281).
	void onBackPressed() override;

	// Port-only: drops the saved state the no-arg restore constructor reads
	// (Java's no-arg constructor reads INSTANCE instead). hide() calls it.
	static void clearSaved();

private:
	// Java (:239-264).
	void setup(
		actors::hero::Talent replacing, int32_t tier,
		const spd::LinkedHashMap<actors::hero::Talent, int32_t>& replaceOptions);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
