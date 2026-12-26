// Tests for the SPD root UI/action/asset ports.
//
// WHAT THIS PINS
//  1. The SPDAction <-> HalAction bridge is a bijection: one entry per HAL
//     action, unique non-empty names, distinct GameActions, and a round trip.
//  2. The full Java SPDAction constant set is registered with unique names.
//  3. Default bindings are valid HAL action keys and registered, non-NONE
//     GameActions, and installDefaultBindings() writes them into KeyBindings.
//  4. Assets keeps the exact Java path strings (spot checks) and Sounds.all
//     has no duplicates and the same length for a null count pointer.
//  5. ShatteredPixelDungeon's version codes match the Java source.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_banner.cpp.

#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "hal/hal.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ShatteredPixelDungeon;
using spd::game::com::watabou::input::GameAction;
using spd::game::com::watabou::input::KeyBindings;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkAsset(const char* path, const char* what) {
	check(path != nullptr, what);
	if (path != nullptr) {
		check(path[0] != '\0', what);
	}
}

}  // namespace

int main() {
	// ---------------------------------------- 1: HAL <-> SPDAction bijection
	{
		std::set<std::string> names;
		std::set<int> codes;

		for (int i = 0; i < HAL_ACT_COUNT; ++i) {
			const HalAction hal = static_cast<HalAction>(i);
			const GameAction act = SPDAction::actionFor(hal);
			const char* name = SPDAction::nameFor(hal);

			check(name != nullptr && name[0] != '\0',
			      "every HAL action has a non-empty name");
			if (name != nullptr) {
				check(names.insert(std::string(name)).second,
				      "HAL action names are unique");
				check(std::strcmp(name, hal_action_name(i)) == 0,
				      "SPDAction keeps the HAL's action name");
			}

			check(act.code() >= 0 && act.code() < GameAction::totalActions(),
			      "every HAL action resolves to a registered GameAction");
			check(codes.insert(act.code()).second,
			      "HAL actions map to distinct GameActions");
			check(SPDAction::halActionFor(act) == hal,
			      "HAL -> SPDAction -> HAL round-trips");
		}

		check(SPDAction::halEntryCount() == HAL_ACT_COUNT,
		      "the bridge has one entry per HAL action");
		check(static_cast<int>(names.size()) == HAL_ACT_COUNT,
		      "the name table is a bijection");
		check(static_cast<int>(codes.size()) == HAL_ACT_COUNT,
		      "the action table is a bijection");
	}

	// ------------------------------------- 2: the Java SPDAction constant set
	{
		const GameAction javaActions[] = {
		    SPDAction::NONE(),       SPDAction::BACK(),
		    SPDAction::LEFT_CLICK(), SPDAction::RIGHT_CLICK(),
		    SPDAction::MIDDLE_CLICK(),

		    SPDAction::N(), SPDAction::W(), SPDAction::S(), SPDAction::E(),
		    SPDAction::NW(), SPDAction::NE(), SPDAction::SW(), SPDAction::SE(),
		    SPDAction::WAIT_OR_PICKUP(),

		    SPDAction::INVENTORY(), SPDAction::INVENTORY_SELECTOR(),
		    SPDAction::QUICKSLOT_SELECTOR(), SPDAction::QUICKSLOT_1(),
		    SPDAction::QUICKSLOT_2(), SPDAction::QUICKSLOT_3(),
		    SPDAction::QUICKSLOT_4(), SPDAction::QUICKSLOT_5(),
		    SPDAction::QUICKSLOT_6(),

		    SPDAction::BAG_1(), SPDAction::BAG_2(), SPDAction::BAG_3(),
		    SPDAction::BAG_4(), SPDAction::BAG_5(),

		    SPDAction::EXAMINE(), SPDAction::WAIT(), SPDAction::REST(),

		    SPDAction::TAG_ATTACK(), SPDAction::TAG_ACTION(),
		    SPDAction::TAG_LOOT(), SPDAction::TAG_RESUME(),

		    SPDAction::CYCLE(),

		    SPDAction::HERO_INFO(), SPDAction::JOURNAL(),

		    SPDAction::ZOOM_IN(), SPDAction::ZOOM_OUT()};

		const int count =
		    static_cast<int>(sizeof(javaActions) / sizeof(javaActions[0]));
		check(count == 40, "all 40 Java SPDAction constants are exposed");

		std::set<std::string> javaNames;
		for (const GameAction& act : javaActions) {
			const char* name = act.name();
			check(name != nullptr && name[0] != '\0',
			      "every SPDAction constant has a name");
			if (name != nullptr) {
				check(javaNames.insert(std::string(name)).second,
				      "SPDAction constant names are unique");
			}
			check(act.code() >= 0 && act.code() < GameAction::totalActions(),
			      "every SPDAction constant is registered");
		}

		check(SPDAction::NONE() == GameAction::none(),
		      "NONE is GameAction.NONE");
		check(SPDAction::BACK() == GameAction::back(),
		      "BACK is GameAction.BACK");
	}

	// ------------------------------------------------ 3: default bindings
	{
		const std::map<int, GameAction> defaults = SPDAction::getDefaults();
		check(!defaults.empty(), "there are default bindings");
		check(defaults.count(HAL_ACT_NONE) == 0u,
		      "NONE is not a binding key");
		check(static_cast<int>(defaults.size()) == HAL_ACT_COUNT - 1,
		      "every non-NONE HAL action is bound");

		for (const auto& binding : defaults) {
			check(binding.first > HAL_ACT_NONE &&
			          binding.first < HAL_ACT_COUNT,
			      "binding keys are HAL actions");
			check(binding.second != GameAction::none(),
			      "no default binding is NONE");
			check(binding.second ==
			          SPDAction::actionFor(
			              static_cast<HalAction>(binding.first)),
			      "the binding matches the semantic table");
		}

		SPDAction::installDefaultBindings();
		const std::map<int, GameAction>& installed =
		    KeyBindings::getAllBindings();
		for (const auto& binding : defaults) {
			check(installed.count(binding.first) == 1u,
			      "installDefaultBindings writes every binding");
		}
	}

	// --------------------------------------------------------- 4: Assets
	{
		// Exact Java values, one representative per group.
		check(std::strcmp(Assets::Effects::EFFECTS,
		                  "effects/effects.png") == 0,
		      "Effects::EFFECTS keeps the Java path");
		check(std::strcmp(Assets::Environment::TERRAIN_FEATURES,
		                  "environment/terrain_features.png") == 0,
		      "Environment::TERRAIN_FEATURES keeps the Java path");
		check(std::strcmp(Assets::Fonts::PIXELFONT,
		                  "fonts/pixel_font.png") == 0,
		      "Fonts::PIXELFONT keeps the Java path");
		check(std::strcmp(Assets::Interfaces::CHROME,
		                  "interfaces/chrome.png") == 0,
		      "Interfaces::CHROME keeps the Java path");
		check(std::strcmp(Assets::Messages::ACTORS,
		                  "messages/actors/actors") == 0,
		      "Messages::ACTORS keeps the Java bundle path");
		check(std::strcmp(Assets::Music::THEME_1,
		                  "music/theme_1.ogg") == 0,
		      "Music::THEME_1 keeps the Java path");
		check(std::strcmp(Assets::Sounds::CLICK, "sounds/click.mp3") == 0,
		      "Sounds::CLICK keeps the Java path");
		check(std::strcmp(Assets::Splashes::WARRIOR,
		                  "splashes/warrior.jpg") == 0,
		      "Splashes::WARRIOR keeps the Java path");
		check(std::strcmp(Assets::Splashes::Title::ARCHS,
		                  "splashes/title/archs.png") == 0,
		      "Splashes::Title::ARCHS keeps the Java path");
		check(std::strcmp(Assets::Sprites::ITEMS, "sprites/items.png") == 0,
		      "Sprites::ITEMS keeps the Java path");

		// A few more groups are non-null and non-empty.
		checkAsset(Assets::Environment::HALLS_SP, "custom tile path");
		checkAsset(Assets::Interfaces::RADIAL_MENU, "radial menu path");
		checkAsset(Assets::Music::HALLS_BOSS_FINALE, "music path");
		checkAsset(Assets::Sprites::VAULT_BOSS_ELEMENTAL, "sprite path");

		// Sounds.all: same length with and without the out pointer,
		// non-empty, unique entries.
		int soundCount = 0;
		const char* const* sounds = Assets::Sounds::all(&soundCount);
		check(soundCount == 67, "Sounds.all has the 67 Java entries");
		check(sounds == Assets::Sounds::all(nullptr),
		      "the count pointer is optional");

		std::set<std::string> soundNames;
		for (int i = 0; i < soundCount; ++i) {
			checkAsset(sounds[i], "every Sounds.all entry is a path");
			if (sounds[i] != nullptr) {
				check(soundNames.insert(std::string(sounds[i])).second,
				      "Sounds.all has no duplicates");
			}
		}
	}

	// --------------------------------- 5: ShatteredPixelDungeon versions
	{
		check(ShatteredPixelDungeon::v1_2_3 == 628, "v1_2_3 is 628");
		check(ShatteredPixelDungeon::v3_1_1 == 850, "v3_1_1 is 850");
		check(ShatteredPixelDungeon::v3_2_1 == 861, "v3_2_1 is 861");
		check(ShatteredPixelDungeon::v3_2_5 == 877, "v3_2_5 is 877");
		check(ShatteredPixelDungeon::v3_3_0 == 883, "v3_3_0 is 883");
		check(ShatteredPixelDungeon::v4_0_0 == 911, "v4_0_0 is 911");

		check(std::strstr(ShatteredPixelDungeon::SAVE_ALIAS_NEW,
		                  "WornKey") != nullptr,
		      "the save alias target is WornKey");
		check(std::strstr(ShatteredPixelDungeon::SAVE_ALIAS_OLD,
		                  "SkeletonKey") != nullptr,
		      "the save alias source is SkeletonKey");
	}

	// ----------------------- 6: saveBindings / loadBindings persistence
	{
		using spd::game::com::watabou::utils::FileUtils;
		FileUtils::setDefaultFileProperties(FileUtils::FileType::Local,
		                                    spd::String(""));
		(void)FileUtils::deleteFile(spd::String("keybinds.dat"));

		KeyBindings::clearBindings();
		SPDAction::loadBindings();
		const std::map<int, GameAction> defaults = SPDAction::getDefaults();
		check(KeyBindings::getAllBindings().size() == defaults.size(),
		      "loadBindings falls back to defaults when file is missing");

		KeyBindings::bind(HAL_ACT_N, SPDAction::S());
		KeyBindings::bind(HAL_ACT_S, SPDAction::N());
		KeyBindings::unbind(HAL_ACT_REST);
		SPDAction::saveBindings();

		KeyBindings::clearBindings();
		SPDAction::loadBindings();

		const std::map<int, GameAction>& reloaded =
		    KeyBindings::getAllBindings();
		check(reloaded.count(HAL_ACT_N) == 1u &&
		          reloaded.at(HAL_ACT_N) == SPDAction::S(),
		      "remapped HAL_ACT_N persists across loadBindings()");
		check(reloaded.count(HAL_ACT_S) == 1u &&
		          reloaded.at(HAL_ACT_S) == SPDAction::N(),
		      "remapped HAL_ACT_S persists across loadBindings()");
		check(KeyBindings::getFirstKeyForAction(SPDAction::REST(), false) == 0,
		      "unbound REST persists across loadBindings()");
		check(reloaded.count(HAL_ACT_INVENTORY) == 1u &&
		          reloaded.at(HAL_ACT_INVENTORY) == SPDAction::INVENTORY(),
		      "untouched default INVENTORY remains bound");

		(void)FileUtils::deleteFile(spd::String("keybinds.dat"));
		SPDAction::installDefaultBindings();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("assets_action: all %d checks passed\n", g_checks);
	return 0;
}
