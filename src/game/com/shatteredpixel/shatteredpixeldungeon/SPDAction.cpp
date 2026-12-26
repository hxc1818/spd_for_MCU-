// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.SPDAction.
// See SPDAction.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"

#include "compat/Bundle.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

constexpr const char* BINDINGS_FILE = "keybinds.dat";

using spd::game::com::watabou::input::GameAction;

// Java's static fields, in declaration order. The five predefined actions
// already exist in the GameAction registry; every SPDAction constant after
// them is registered here, exactly once, in the same order as the Java source
// so the codes are stable across runs.
struct ActionSet {
	GameAction none;
	GameAction back;
	GameAction leftClick;
	GameAction rightClick;
	GameAction middleClick;

	GameAction n;
	GameAction w;
	GameAction s;
	GameAction e;
	GameAction nw;
	GameAction ne;
	GameAction sw;
	GameAction se;
	GameAction waitOrPickup;

	GameAction inventory;
	GameAction inventorySelector;
	GameAction quickslotSelector;
	GameAction quickslot1;
	GameAction quickslot2;
	GameAction quickslot3;
	GameAction quickslot4;
	GameAction quickslot5;
	GameAction quickslot6;

	GameAction bag1;
	GameAction bag2;
	GameAction bag3;
	GameAction bag4;
	GameAction bag5;

	GameAction examine;
	GameAction wait;
	GameAction rest;

	GameAction tagAttack;
	GameAction tagAction;
	GameAction tagLoot;
	GameAction tagResume;

	GameAction cycle;
	GameAction heroInfo;
	GameAction journal;
	GameAction zoomIn;
	GameAction zoomOut;

	// Port-only: the HAL's UI actions with no Java SPDAction constant. Their
	// names match hal_action_name() so the HAL table below is self-describing.
	GameAction confirm;
	GameAction confirmAlt;
	GameAction menu;

	ActionSet()
	    : none(GameAction::none()),
	      back(GameAction::back()),
	      leftClick(GameAction::leftClick()),
	      rightClick(GameAction::rightClick()),
	      middleClick(GameAction::middleClick()) {
		// Java :50-58.
		n = GameAction::registerAction("n");
		w = GameAction::registerAction("w");
		s = GameAction::registerAction("s");
		e = GameAction::registerAction("e");
		nw = GameAction::registerAction("nw");
		ne = GameAction::registerAction("ne");
		sw = GameAction::registerAction("sw");
		se = GameAction::registerAction("se");
		waitOrPickup = GameAction::registerAction("wait_or_pickup");

		// Java :60-74.
		inventory = GameAction::registerAction("inventory");
		inventorySelector = GameAction::registerAction("inventory_selector");
		quickslotSelector = GameAction::registerAction("quickslot_selector");
		quickslot1 = GameAction::registerAction("quickslot_1");
		quickslot2 = GameAction::registerAction("quickslot_2");
		quickslot3 = GameAction::registerAction("quickslot_3");
		quickslot4 = GameAction::registerAction("quickslot_4");
		quickslot5 = GameAction::registerAction("quickslot_5");
		quickslot6 = GameAction::registerAction("quickslot_6");

		bag1 = GameAction::registerAction("bag_1");
		bag2 = GameAction::registerAction("bag_2");
		bag3 = GameAction::registerAction("bag_3");
		bag4 = GameAction::registerAction("bag_4");
		bag5 = GameAction::registerAction("bag_5");

		// Java :76-78.
		examine = GameAction::registerAction("examine");
		wait = GameAction::registerAction("wait");
		rest = GameAction::registerAction("rest");

		// Java :80-83.
		tagAttack = GameAction::registerAction("tag_attack");
		tagAction = GameAction::registerAction("tag_action");
		tagLoot = GameAction::registerAction("tag_loot");
		tagResume = GameAction::registerAction("tag_resume");

		// Java :85-91.
		cycle = GameAction::registerAction("cycle");
		heroInfo = GameAction::registerAction("hero_info");
		journal = GameAction::registerAction("journal");
		zoomIn = GameAction::registerAction("zoom_in");
		zoomOut = GameAction::registerAction("zoom_out");

		confirm = GameAction::registerAction("confirm");
		confirmAlt = GameAction::registerAction("confirm_alt");
		menu = GameAction::registerAction("menu");
	}
};

ActionSet& actionSet() {
	static ActionSet set;
	return set;
}

// The HalAction -> GameAction bridge, indexed by HalAction. Every HAL action
// appears exactly once, so nameFor() is a bijection and the names are unique.
struct HalTable {
	GameAction entries[HAL_ACT_COUNT];

	HalTable() {
		const ActionSet& a = actionSet();

		entries[HAL_ACT_NONE] = a.none;

		entries[HAL_ACT_N] = a.n;
		entries[HAL_ACT_S] = a.s;
		entries[HAL_ACT_E] = a.e;
		entries[HAL_ACT_W] = a.w;
		entries[HAL_ACT_NW] = a.nw;
		entries[HAL_ACT_NE] = a.ne;
		entries[HAL_ACT_SW] = a.sw;
		entries[HAL_ACT_SE] = a.se;
		entries[HAL_ACT_WAIT_OR_PICKUP] = a.waitOrPickup;

		entries[HAL_ACT_INVENTORY] = a.inventory;
		entries[HAL_ACT_QUICKSLOT_1] = a.quickslot1;
		entries[HAL_ACT_QUICKSLOT_2] = a.quickslot2;
		entries[HAL_ACT_QUICKSLOT_3] = a.quickslot3;
		entries[HAL_ACT_QUICKSLOT_4] = a.quickslot4;
		entries[HAL_ACT_QUICKSLOT_5] = a.quickslot5;
		entries[HAL_ACT_QUICKSLOT_6] = a.quickslot6;

		entries[HAL_ACT_EXAMINE] = a.examine;
		entries[HAL_ACT_REST] = a.rest;

		entries[HAL_ACT_BACK] = a.back;
		entries[HAL_ACT_CONFIRM] = a.confirm;
		entries[HAL_ACT_CONFIRM_ALT] = a.confirmAlt;
		entries[HAL_ACT_CYCLE] = a.cycle;
		entries[HAL_ACT_ZOOM_IN] = a.zoomIn;
		entries[HAL_ACT_ZOOM_OUT] = a.zoomOut;
		entries[HAL_ACT_HERO_INFO] = a.heroInfo;
		entries[HAL_ACT_JOURNAL] = a.journal;
		entries[HAL_ACT_MENU] = a.menu;

		entries[HAL_ACT_TAG_ATTACK] = a.tagAttack;
		entries[HAL_ACT_TAG_ACTION] = a.tagAction;
		entries[HAL_ACT_TAG_LOOT] = a.tagLoot;
		entries[HAL_ACT_TAG_RESUME] = a.tagResume;
	}
};

HalTable& halTable() {
	static HalTable table;
	return table;
}

}  // namespace

// -- predefined actions ----------------------------------------------------

GameAction SPDAction::NONE() { return actionSet().none; }
GameAction SPDAction::BACK() { return actionSet().back; }

GameAction SPDAction::LEFT_CLICK() { return actionSet().leftClick; }
GameAction SPDAction::RIGHT_CLICK() { return actionSet().rightClick; }
GameAction SPDAction::MIDDLE_CLICK() { return actionSet().middleClick; }

// -- movement / turn -------------------------------------------------------

GameAction SPDAction::N() { return actionSet().n; }
GameAction SPDAction::W() { return actionSet().w; }
GameAction SPDAction::S() { return actionSet().s; }
GameAction SPDAction::E() { return actionSet().e; }
GameAction SPDAction::NW() { return actionSet().nw; }
GameAction SPDAction::NE() { return actionSet().ne; }
GameAction SPDAction::SW() { return actionSet().sw; }
GameAction SPDAction::SE() { return actionSet().se; }
GameAction SPDAction::WAIT_OR_PICKUP() { return actionSet().waitOrPickup; }

// -- inventory & quickslots ------------------------------------------------

GameAction SPDAction::INVENTORY() { return actionSet().inventory; }
GameAction SPDAction::INVENTORY_SELECTOR() { return actionSet().inventorySelector; }
GameAction SPDAction::QUICKSLOT_SELECTOR() { return actionSet().quickslotSelector; }
GameAction SPDAction::QUICKSLOT_1() { return actionSet().quickslot1; }
GameAction SPDAction::QUICKSLOT_2() { return actionSet().quickslot2; }
GameAction SPDAction::QUICKSLOT_3() { return actionSet().quickslot3; }
GameAction SPDAction::QUICKSLOT_4() { return actionSet().quickslot4; }
GameAction SPDAction::QUICKSLOT_5() { return actionSet().quickslot5; }
GameAction SPDAction::QUICKSLOT_6() { return actionSet().quickslot6; }

GameAction SPDAction::BAG_1() { return actionSet().bag1; }
GameAction SPDAction::BAG_2() { return actionSet().bag2; }
GameAction SPDAction::BAG_3() { return actionSet().bag3; }
GameAction SPDAction::BAG_4() { return actionSet().bag4; }
GameAction SPDAction::BAG_5() { return actionSet().bag5; }

// -- inspect / rest --------------------------------------------------------

GameAction SPDAction::EXAMINE() { return actionSet().examine; }
GameAction SPDAction::WAIT() { return actionSet().wait; }
GameAction SPDAction::REST() { return actionSet().rest; }

// -- auto-target tags ------------------------------------------------------

GameAction SPDAction::TAG_ATTACK() { return actionSet().tagAttack; }
GameAction SPDAction::TAG_ACTION() { return actionSet().tagAction; }
GameAction SPDAction::TAG_LOOT() { return actionSet().tagLoot; }
GameAction SPDAction::TAG_RESUME() { return actionSet().tagResume; }

// -- UI navigation ---------------------------------------------------------

GameAction SPDAction::CYCLE() { return actionSet().cycle; }

GameAction SPDAction::HERO_INFO() { return actionSet().heroInfo; }
GameAction SPDAction::JOURNAL() { return actionSet().journal; }

GameAction SPDAction::ZOOM_IN() { return actionSet().zoomIn; }
GameAction SPDAction::ZOOM_OUT() { return actionSet().zoomOut; }

// -- port-only HAL extras --------------------------------------------------

GameAction SPDAction::CONFIRM() { return actionSet().confirm; }
GameAction SPDAction::CONFIRM_ALT() { return actionSet().confirmAlt; }
GameAction SPDAction::MENU() { return actionSet().menu; }

// -- HAL bridge ------------------------------------------------------------

GameAction SPDAction::actionFor(HalAction hal) {
	const int index = static_cast<int>(hal);
	if (index < 0 || index >= HAL_ACT_COUNT) {
		return GameAction::none();
	}
	return halTable().entries[index];
}

HalAction SPDAction::halActionFor(const GameAction& gameAction) {
	for (int i = 0; i < HAL_ACT_COUNT; ++i) {
		if (halTable().entries[i] == gameAction) {
			return static_cast<HalAction>(i);
		}
	}
	return HAL_ACT_COUNT;
}

const char* SPDAction::nameFor(HalAction hal) {
	return actionFor(hal).name();
}

int SPDAction::halEntryCount() {
	return HAL_ACT_COUNT;
}

// -- default bindings ------------------------------------------------------

std::map<int, GameAction> SPDAction::getDefaults() {
	std::map<int, GameAction> defaults;
	for (int i = static_cast<int>(HAL_ACT_NONE) + 1; i < HAL_ACT_COUNT; ++i) {
		defaults[i] = halTable().entries[i];
	}
	return defaults;
}

void SPDAction::installDefaultBindings() {
	const std::map<int, GameAction> defaults = getDefaults();
	for (const auto& binding : defaults) {
		watabou::input::KeyBindings::bind(binding.first, binding.second);
	}
}

void SPDAction::loadBindings() {
	const std::map<int, GameAction> defaultsCopy = getDefaults();

	spd::Bundle b;
	if (!watabou::utils::FileUtils::bundleFromFile(
	        spd::String(BINDINGS_FILE), b)) {
		watabou::input::KeyBindings::clearBindings();
		installDefaultBindings();
		return;
	}

	const spd::Bundle firstKeys = b.getBundle("first_keys");
	const spd::Bundle secondKeys = b.getBundle("second_keys");
	const spd::Bundle thirdKeys = b.getBundle("third_keys");

	std::map<int, GameAction> defaults = defaultsCopy;
	std::map<int, GameAction> merged;

	auto popFirstDefault = [&defaults](const GameAction& a) -> int {
		for (auto it = defaults.begin(); it != defaults.end(); ++it) {
			if (it->second == a) {
				const int key = it->first;
				defaults.erase(it);
				return key;
			}
		}
		return 0;
	};

	const spd::Bundle* const slots[3] = {&firstKeys, &secondKeys, &thirdKeys};
	for (int code = 1; code < GameAction::totalActions(); ++code) {
		const GameAction a = GameAction::fromCode(code);
		const char* const name = a.name();
		if (name == nullptr || name[0] == '\0') {
			continue;
		}
		for (int s = 0; s < 3; ++s) {
			const spd::Bundle* const slot = slots[s];
			if (!slot->isNull() && slot->contains(name)) {
				const int key = slot->getInt(name);
				if (key == 0) {
					break;
				}
				if (key > HAL_ACT_NONE && key < HAL_ACT_COUNT) {
					merged[key] = a;
					(void)popFirstDefault(a);
				} else {
					const int defKey = popFirstDefault(a);
					if (defKey != 0) {
						merged[defKey] = a;
					}
				}
			} else {
				const int defKey = popFirstDefault(a);
				if (defKey != 0) {
					merged[defKey] = a;
				}
			}
		}
	}

	watabou::input::KeyBindings::clearBindings();
	for (const auto& entry : merged) {
		watabou::input::KeyBindings::bind(entry.first, entry.second);
	}
}

void SPDAction::saveBindings() {
	const std::map<int, GameAction> defaults = getDefaults();
	const std::map<int, GameAction>& curBindings =
	    watabou::input::KeyBindings::getAllBindings();

	spd::Bundle b;
	spd::Bundle firstKeys;
	spd::Bundle secondKeys;
	spd::Bundle thirdKeys;

	for (int code = 1; code < GameAction::totalActions(); ++code) {
		const GameAction a = GameAction::fromCode(code);
		const char* const name = a.name();
		if (name == nullptr || name[0] == '\0') {
			continue;
		}

		int firstDef = 0;
		int secondDef = 0;
		int thirdDef = 0;
		for (const auto& entry : defaults) {
			if (entry.second == a) {
				if (firstDef == 0) firstDef = entry.first;
				else if (secondDef == 0) secondDef = entry.first;
				else thirdDef = entry.first;
			}
		}

		int firstCur = 0;
		int secondCur = 0;
		int thirdCur = 0;
		for (const auto& entry : curBindings) {
			if (entry.second == a) {
				if (firstCur == 0) firstCur = entry.first;
				else if (secondCur == 0) secondCur = entry.first;
				else thirdCur = entry.first;
			}
		}

		if (firstCur != firstDef) {
			firstKeys.putInt(name, firstCur);
		}
		if (secondCur != secondDef) {
			secondKeys.putInt(name, secondCur);
		}
		if (thirdCur != thirdDef) {
			thirdKeys.putInt(name, thirdCur);
		}
	}

	b.putBundle("first_keys", firstKeys);
	b.putBundle("second_keys", secondKeys);
	b.putBundle("third_keys", thirdKeys);

	(void)watabou::utils::FileUtils::bundleToFile(
	    spd::String(BINDINGS_FILE), b);
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
