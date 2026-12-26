// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.SPDAction
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/SPDAction.java
//
// WHAT THIS IS: the semantic action table. Java's SPDAction extends
// com.watabou.input.GameAction, registers the game's own actions in source
// order, and owns the default keyboard/mouse bindings. The C++ port keeps the
// action set on top of the already-ported GameAction registry
// (game/com/watabou/input/GameAction.h) and bridges it to the HAL.
//
// HOW IT MAPS ONTO HalAction
//   The HAL is the keyboard on this platform and already resolves physical
//   keys to semantic actions (hal.h: "Semantic actions, mirroring SPDAction").
//   KeyEvent::code is therefore an enum HalAction, not a raw libGDX key code,
//   so Java's `LinkedHashMap<Integer, GameAction> defaultBindings` becomes a
//   table indexed by HalAction. The table is a bijection: every HalAction has
//   exactly one GameAction and every entry has a unique name. That is the
//   port's replacement for the raw-key map, which cannot be reproduced
//   faithfully because raw keys never reach the game.
//
//   HAL-only UI actions (confirm, confirm_alt, menu) have no SPDAction
//   constant in Java; the port registers them under the HAL's own names so the
//   table stays complete. Conversely the Java-only actions the HAL never
//   produces (left/right/middle click, inventory/quickslot selectors, bags,
//   wait) are still registered and exposed here for the UI code that triggers
//   them directly -- they just are not reachable from a HalAction.
//
// PORT NOTES
//   * Key-binding persistence (loadBindings/saveBindings, keybinds.dat via
//     Bundle + FileUtils) persists only entries that differ from defaults.
//     Controller bindings are not ported: hal.h has no controller input
//     (KeyBindings.h documents the same gap).
//   * Hard bindings (Android BACK/MENU, desktop fullscreen keys) are raw-key
//     concerns the HAL owns; only the semantic BACK binding is meaningful.
//   * Registration is lazy (function-local statics), so there is no static
//     initialisation order dependency. Like Java's static initialiser it
//     happens once per process.
#pragma once

#include <map>

#include "game/com/watabou/input/GameAction.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class SPDAction {
public:
	// -- references to GameAction's predefined actions (Java :42-46) --------
	static watabou::input::GameAction NONE();
	static watabou::input::GameAction BACK();

	static watabou::input::GameAction LEFT_CLICK();
	static watabou::input::GameAction RIGHT_CLICK();
	static watabou::input::GameAction MIDDLE_CLICK();

	// -- movement / turn (Java :50-58) --------------------------------------
	static watabou::input::GameAction N();
	static watabou::input::GameAction W();
	static watabou::input::GameAction S();
	static watabou::input::GameAction E();
	static watabou::input::GameAction NW();
	static watabou::input::GameAction NE();
	static watabou::input::GameAction SW();
	static watabou::input::GameAction SE();
	static watabou::input::GameAction WAIT_OR_PICKUP();

	// -- inventory & quickslots (Java :60-74) -------------------------------
	static watabou::input::GameAction INVENTORY();
	static watabou::input::GameAction INVENTORY_SELECTOR();
	static watabou::input::GameAction QUICKSLOT_SELECTOR();
	static watabou::input::GameAction QUICKSLOT_1();
	static watabou::input::GameAction QUICKSLOT_2();
	static watabou::input::GameAction QUICKSLOT_3();
	static watabou::input::GameAction QUICKSLOT_4();
	static watabou::input::GameAction QUICKSLOT_5();
	static watabou::input::GameAction QUICKSLOT_6();

	static watabou::input::GameAction BAG_1();
	static watabou::input::GameAction BAG_2();
	static watabou::input::GameAction BAG_3();
	static watabou::input::GameAction BAG_4();
	static watabou::input::GameAction BAG_5();

	// -- inspect / rest (Java :76-78) ---------------------------------------
	static watabou::input::GameAction EXAMINE();
	static watabou::input::GameAction WAIT();
	static watabou::input::GameAction REST();

	// -- auto-target tags (Java :80-83) -------------------------------------
	static watabou::input::GameAction TAG_ATTACK();
	static watabou::input::GameAction TAG_ACTION();
	static watabou::input::GameAction TAG_LOOT();
	static watabou::input::GameAction TAG_RESUME();

	// -- UI navigation (Java :85-91) ---------------------------------------
	static watabou::input::GameAction CYCLE();

	static watabou::input::GameAction HERO_INFO();
	static watabou::input::GameAction JOURNAL();

	static watabou::input::GameAction ZOOM_IN();
	static watabou::input::GameAction ZOOM_OUT();

	// -- port-only actions for HAL UI actions Java does not name -----------
	static watabou::input::GameAction CONFIRM();
	static watabou::input::GameAction CONFIRM_ALT();
	static watabou::input::GameAction MENU();

	// -- HAL bridge --------------------------------------------------------
	// The GameAction a HAL semantic action resolves to. Out-of-range values
	// return NONE().
	static watabou::input::GameAction actionFor(HalAction hal);
	// The HAL action for a GameAction, or HAL_ACT_COUNT when the action is
	// Java-only (not produced by the HAL).
	static HalAction halActionFor(const watabou::input::GameAction& gameAction);
	// The unique, non-empty name of a HAL action's GameAction.
	static const char* nameFor(HalAction hal);
	// Number of entries in the HAL bridge table (== HAL_ACT_COUNT).
	static int halEntryCount();

	// -- default bindings (Java :93-154) ------------------------------------
	// Java returns a copy of defaultBindings. Keys are HalAction values; the
	// NONE action is not a key.
	static std::map<int, watabou::input::GameAction> getDefaults();
	// Writes getDefaults() into KeyBindings. Java's loadBindings() does this
	// when nothing is stored yet (and as the failure fallback).
	static void installDefaultBindings();
	// Loads keybinds.dat (falling back to installDefaultBindings() when missing
	// or invalid) and saves deviations from defaults back to keybinds.dat.
	static void loadBindings();
	static void saveBindings();
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
