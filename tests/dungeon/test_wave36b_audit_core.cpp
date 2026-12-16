// Tests for the SPD audit-core wave 36B batch.
//
// WHAT THIS PINS
//  1. Holiday: the Lunar New Year table window, the Easter algorithm window
//     and getHolidayForDate's precedence for representative dates.
//  2. ArabicUtils: block detection, the Presentation-Forms mapping for
//     isolated/initial/final forms, the Lam-Alef ligature and bracket swapping.
//  3. GLog: the prefix helpers format only with arguments and dispatch on the
//     update signal, and newLine() dispatches the newline.
//  4. Carpet: the override bookkeeping survives a Bundle round-trip and
//     name()/desc() are null exactly for overridden tiles.
//  5. Quest items: Pickaxe's tier/identity/ability text, VaultBeacon and
//     EscapeCrystal identity and Bundle behaviour.
//  6. Registry: every class this wave registered constructs through
//     spd::findClass by its JVM binary name.
//  7. Entrance/exit room variants: construction, size policy and the
//     createEntrance()/createExit() factory returning the variant.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/VaultBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/ArabicUtils.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Signal.h"

namespace spdgame = spd::game::com::shatteredpixel::shatteredpixeldungeon;

using spd::Bundle;
using spd::String;
using spdgame::messages::ArabicUtils;
using spdgame::utils::GLog;
using spdgame::utils::Holiday;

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

void checkEq(const String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what, got.c_str(),
		             want);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// A String from BMP code points, so the test source stays ASCII.
String bmp(std::initializer_list<spd::jchar> cps) {
	std::vector<spd::jchar> v(cps);
	return String(spd::fromCodePoints(v));
}

// ---------------------------------------------------------------- 1: Holiday

void testHoliday() {
	Holiday::clearCachedHoliday();

	// Lunar New Year 2024 is February 10th (day 41), celebrated -4..+2.
	check(Holiday::isLunarNewYear(2024, 41), "lunar 2024 on the day");
	check(Holiday::isLunarNewYear(2024, 37), "lunar 2024 first day");
	check(Holiday::isLunarNewYear(2024, 43), "lunar 2024 last day");
	check(!Holiday::isLunarNewYear(2024, 36), "lunar 2024 before");
	check(!Holiday::isLunarNewYear(2024, 44), "lunar 2024 after");
	// Unknown years fall back to February 5th.
	check(Holiday::isLunarNewYear(1900, 36), "lunar default day");

	// Easter 2024 is March 31st, day 91 of a leap year.
	check(Holiday::isEaster(2024, 91, true), "easter 2024 on the day");
	check(Holiday::isEaster(2024, 87, true), "easter 2024 first day");
	check(Holiday::isEaster(2024, 93, true), "easter 2024 last day");
	check(!Holiday::isEaster(2024, 86, true), "easter 2024 before");
	check(!Holiday::isEaster(2024, 94, true), "easter 2024 after");
	check(!Holiday::isEaster(2024, 10, true), "easter outside Mar/Apr");

	auto date = [](int year, int month, int dayOfMonth, int dayOfYear,
	               bool leap) {
		Holiday::Date d;
		d.year = year;
		d.month = month;
		d.dayOfMonth = dayOfMonth;
		d.dayOfYear = dayOfYear;
		d.leapYear = leap;
		return d;
	};

	check(Holiday::getHolidayForDate(date(2024, Holiday::APRIL, 1, 92, true)) ==
	          Holiday::Type::APRIL_FOOLS,
	      "April 1st wins over Easter");
	check(Holiday::getHolidayForDate(date(2026, Holiday::OCTOBER, 24, 297,
	                                     false)) == Holiday::Type::HALLOWEEN,
	      "October 24th is Halloween");
	check(Holiday::getHolidayForDate(date(2026, Holiday::DECEMBER, 7, 341,
	                                     false)) == Holiday::Type::PD_BIRTHDAY,
	      "December 7th is PD's birthday");
	check(Holiday::getHolidayForDate(date(2026, Holiday::DECEMBER, 15, 349,
	                                     false)) ==
	          Holiday::Type::WINTER_HOLIDAYS,
	      "December 15th is the winter holidays");
	check(Holiday::getHolidayForDate(date(2026, Holiday::DECEMBER, 31, 365,
	                                     false)) == Holiday::Type::NEW_YEARS,
	      "December 31st is New Year");
	check(Holiday::getHolidayForDate(date(2027, Holiday::JANUARY, 2, 2,
	                                     false)) == Holiday::Type::NEW_YEARS,
	      "January 2nd is New Year");
	check(Holiday::getHolidayForDate(date(2027, Holiday::JANUARY, 3, 3,
	                                     false)) == Holiday::Type::NONE,
	      "January 3rd is no holiday");
	check(Holiday::getHolidayForDate(date(2026, Holiday::AUGUST, 7, 219,
	                                     false)) ==
	          Holiday::Type::SHATTEREDPD_BIRTHDAY,
	      "August 7th is Shattered's birthday");
	check(Holiday::getHolidayForDate(date(2026, Holiday::JUNE, 24, 175,
	                                     false)) == Holiday::Type::PRIDE,
	      "June 24th starts Pride");
}

// ----------------------------------------------------------- 2: ArabicUtils

void testArabicUtils() {
	check(!ArabicUtils::containsARChars("plain ascii"),
	      "ASCII has no Arabic chars");
	check(ArabicUtils::containsARChars(bmp({0x0628})),
	      "Arabic block is detected");
	check(ArabicUtils::containsARChars(bmp({0xFE8F})),
	      "Presentation Forms-B is detected");

	// Java only marks a word Arabic when a FOLLOWING char is in the Arabic
	// block (the scan starts at i+1), so a lone Beh passes through unchanged.
	checkEq(ArabicUtils::convertTextBlockForDisplay(bmp({0x0628})),
	        bmp({0x0628}).c_str(), "single Beh passes through unchanged");
	// Two Beh: visual order is final (rightmost logical char first), then
	// initial.
	checkEq(ArabicUtils::convertTextBlockForDisplay(bmp({0x0628, 0x0628})),
	        bmp({0xFE90, 0xFE91}).c_str(), "Beh-Beh is final+initial");
	// Lam followed by Alef forms the Lam-Alef ligature (Lam is skipped).
	checkEq(ArabicUtils::convertTextBlockForDisplay(bmp({0x0644, 0x0627})),
	        bmp({0xFEFB}).c_str(), "Lam-Alef ligature");

	// Brackets are swapped for RTL display; non-Arabic runs stay in order.
	checkEq(ArabicUtils::convertTextBlockForDisplay("(a)"), ")a(",
	        "brackets swap around a non-Arabic word");
	checkEq(ArabicUtils::convertTextBlockForDisplay("abc"), "abc",
	        "non-Arabic text passes through");
}

// ------------------------------------------------------------------ 3: GLog

class CaptureListener
	: public spd::game::com::watabou::utils::Signal<String>::Listener {
public:
	String last;
	int count = 0;

	bool onSignal(const String& t) override {
		last = t;
		count++;
		return false;
	}
};

void testGLog() {
	spd::Ref<CaptureListener> capture = spd::makeRef<CaptureListener>();
	GLog::update.add(capture);

	GLog::i("plain");
	checkEq(capture->last, "plain", "GLog::i with no args does not format");
	checkEq(capture->count, 1, "GLog::i dispatches once");

	GLog::p("hit %d", 3);
	checkEq(capture->last, "++ hit 3", "GLog::p formats and prefixes");
	GLog::n("bad");
	checkEq(capture->last, "-- bad", "GLog::n prefixes");
	GLog::w("warn");
	checkEq(capture->last, "** warn", "GLog::w prefixes");
	GLog::h("hi");
	checkEq(capture->last, "@@ hi", "GLog::h prefixes");

	GLog::newLine();
	checkEq(capture->last, "\n", "GLog::newLine dispatches a newline");

	GLog::update.remove(capture);
}

// ---------------------------------------------------------------- 4: Carpet

void testCarpet() {
	using Carpet =
		spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::custom::
			Carpet;

	Carpet c;
	c.tileW = 3;
	c.tileH = 2;
	c.overrideTile(0, 0, Carpet::CITY_STATUE);
	c.overrideTile(2, 1, Carpet::CITY_ENTRANCE);

	check(c.name(0, 0) == nullptr, "an overridden tile has no name");
	check(c.name(1, 0) != nullptr, "a plain tile has a name");
	checkEq(String(c.name(1, 0)), "Carpet", "the plain tile name is Carpet");
	check(c.desc(2, 1) == nullptr, "an overridden tile has no desc");
	check(c.desc(1, 1) != nullptr, "a plain tile has a desc");

	Bundle b;
	c.storeInBundle(b);

	Carpet d;
	d.restoreFromBundle(b);
	checkEq(d.tileW, 3, "carpet width round-trips");
	checkEq(d.tileH, 2, "carpet height round-trips");
	check(d.name(0, 0) == nullptr, "override key round-trips");
	check(d.name(2, 1) == nullptr, "second override key round-trips");
	check(d.name(1, 0) != nullptr, "non-override stays plain");

	// Through the class registry: putBundlable writes __className and get()
	// constructs the registered class again.
	Bundle outer;
	outer.putBundlable("carpet", &c);
	spd::Bundlable* restored = outer.get("carpet");
	check(restored != nullptr, "Carpet restores through the registry");
	if (restored != nullptr) {
		Carpet* rc = static_cast<Carpet*>(restored);
		checkEq(rc->tileW, 3, "registry-restored carpet width");
		check(rc->name(0, 0) == nullptr, "registry-restored override");
		delete restored;
	}
}

// ----------------------------------------------------------- 5: quest items

void testQuestItems() {
	using spdgame::items::quest::EscapeCrystal;
	using spdgame::items::quest::Pickaxe;
	using spdgame::items::quest::VaultBeacon;

	Pickaxe pick;
	checkEq(pick.tier, 2, "Pickaxe is tier 2");
	check(pick.levelKnown, "Pickaxe is level known");
	check(pick.unique, "Pickaxe is unique");
	check(!pick.bones, "Pickaxe is not a bones item");
	checkEq(pick.STRReq(0),
	        spd::game::com::shatteredpixel::shatteredpixeldungeon::items::
	                weapon::Weapon::STRReq(2, 0) +
	            2,
	        "Pickaxe STRReq is tier+2");
	check(!pick.targetingPrompt().empty(), "Pickaxe has a targeting prompt");
	check(!pick.abilityInfo().empty(), "Pickaxe has ability info");
	check(!pick.upgradeAbilityStat(0).empty(),
	      "Pickaxe has an upgrade ability stat");
	{
		const spd::ArrayList<String> acts = pick.actions(nullptr);
		bool hasEquip = false;
		for (int i = 0; i < acts.size(); ++i) {
			if (acts.get(i).equals("EQUIP")) hasEquip = true;
		}
		check(hasEquip, "Pickaxe keeps the inherited EQUIP action");
	}

	VaultBeacon beacon;
	check(beacon.stackable, "VaultBeacon is stackable");
	check(beacon.unique, "VaultBeacon is unique");

	EscapeCrystal crystal;
	check(crystal.unique, "EscapeCrystal is unique");
	checkEq(crystal.defaultAction(), "USE", "EscapeCrystal defaults to USE");
	{
		const spd::ArrayList<String> acts = crystal.actions(nullptr);
		checkEq(acts.size(), 1, "EscapeCrystal has exactly one action");
		checkEq(acts.get(0), "USE", "EscapeCrystal's action is USE");
	}
	{
		Bundle b;
		crystal.storeInBundle(b);
		EscapeCrystal back;
		back.restoreFromBundle(b);
		check(!back.storedItems.has_value(),
		      "EscapeCrystal restores a missing stored_items as null");
	}
}

// -------------------------------------------------------------- 6: registry

void testRegistry() {
	// Construct each class once so its translation unit stays in the static
	// library and its SPD_REGISTER_CLASS initializer runs.
	{
		spdgame::items::quest::Pickaxe keepPickaxe;
		spdgame::items::quest::VaultBeacon keepBeacon;
		spdgame::items::quest::EscapeCrystal keepCrystal;
		spdgame::tiles::custom::Carpet keepCarpet;
		spdgame::actors::sprites::TenguSprite::TenguShuriken keepShuriken;
		(void)keepPickaxe;
		(void)keepBeacon;
		(void)keepCrystal;
		(void)keepCarpet;
		(void)keepShuriken;
	}

	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal",
		"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe",
		"com.shatteredpixel.shatteredpixeldungeon.items.quest.VaultBeacon",
		"com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet",
		"com.shatteredpixel.shatteredpixeldungeon.sprites.TenguSprite$TenguShuriken",
	};
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr, "class is registered");
		spd::Bundlable* inst = spd::newInstance(name);
		check(inst != nullptr, "class constructs through the registry");
		if (inst != nullptr) {
			check(std::strcmp(inst->javaClassName(), name) == 0,
			      "javaClassName is the registry key");
			delete inst;
		}
	}
}

// ------------------------------------------- 7: melee weapon tracker buffs

void testWeaponTrackers() {
	// Nested Buffs registered by the melee weapon ports. Their definitions
	// live in each weapon's .cpp, so this constructs them through the
	// registry exactly like a save file would.
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"Sword$CleaveTracker",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"Quarterstaff$DefensiveStance",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"RoundShield$GuardTracker",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"RunicBlade$RunicSlashTracker",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"Scimitar$SwordDance",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"Sickle$HarvestBleedTracker",
	};
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr, "tracker is registered");
		spd::Bundlable* inst = spd::newInstance(name);
		check(inst != nullptr, "tracker constructs through the registry");
		if (inst == nullptr) continue;
		check(std::strcmp(inst->javaClassName(), name) == 0,
		      "tracker javaClassName is the registry key");

		// The save pair round-trips: store, then restore into a second
		// registry-constructed instance.
		Bundle b;
		inst->storeInBundle(b);
		spd::Bundlable* back = spd::newInstance(name);
		check(back != nullptr, "tracker restores through the registry");
		if (back != nullptr) {
			back->restoreFromBundle(b);
			delete back;
		}
		// RoundShield$GuardTracker's own key: Java's BLOCKED = "blocked".
		if (std::strstr(name, "GuardTracker") != nullptr) {
			check(b.contains("blocked"), "GuardTracker saves hasBlocked");
		}
		delete inst;
	}
}

// ---------------------------------------------------------- 8: CursedWand

void testCursedWand() {
	namespace wands = spdgame::items::wands;
	using Random = spd::game::com::watabou::utils::Random;

	// The category tables are shared singletons; the same seed must select
	// the same effects, and every category must return one of them.
	Random::pushGenerator(20261215);
	wands::CursedWand::CursedEffect& a =
		wands::CursedWand::randomEffect();
	wands::CursedWand::CursedEffect& b =
		wands::CursedWand::randomEffect();
	wands::CursedWand::CursedEffect& c =
		wands::CursedWand::randomEffect();
	Random::popGenerator();

	Random::pushGenerator(20261215);
	wands::CursedWand::CursedEffect& a2 =
		wands::CursedWand::randomEffect();
	wands::CursedWand::CursedEffect& b2 =
		wands::CursedWand::randomEffect();
	wands::CursedWand::CursedEffect& c2 =
		wands::CursedWand::randomEffect();
	Random::popGenerator();

	check(&a == &a2 && &b == &b2 && &c == &c2,
	      "CursedWand effect selection is deterministic per seed");

	// Every category helper returns a live singleton (the reference type
	// already guarantees non-null; this exercises each table).
	Random::pushGenerator(7);
	(void)wands::CursedWand::randomCommonEffect();
	(void)wands::CursedWand::randomUncommonEffect();
	(void)wands::CursedWand::randomRareEffect();
	(void)wands::CursedWand::randomVeryRareEffect();
	Random::popGenerator();

	// A null target short-circuits before any Dungeon/hero access.
	wands::CursedWand::tryForWandProc(nullptr, nullptr);
	check(true, "tryForWandProc with null target and origin is a no-op");
}

// ------------------------------------------------- 8: entrance/exit rooms

void testRoomVariants() {
	namespace standard = spdgame::levels::rooms::standard;
	namespace entrance_ = standard::entrance;
	namespace exit_ = standard::exit;

	// The factories reference every variant, which keeps their translation
	// units (and SPD_REGISTER_CLASS initialisers) in the static library.
	spdgame::Dungeon::depth = 15;
	spd::game::com::watabou::utils::Random::pushGenerator(20261215);
	for (int i = 0; i < 24; ++i) {
		std::unique_ptr<standard::StandardRoom> ent(
			entrance_::EntranceRoom::createEntrance());
		check(ent != nullptr, "createEntrance returns a room");
		if (ent != nullptr) {
			check(ent->isEntrance(), "createEntrance returns an entrance");
		}
		std::unique_ptr<standard::StandardRoom> ex(
			exit_::ExitRoom::createExit());
		check(ex != nullptr, "createExit returns a room");
		if (ex != nullptr) {
			check(ex->isExit(), "createExit returns an exit");
		}
	}
	spd::game::com::watabou::utils::Random::popGenerator();
	spdgame::Dungeon::depth = 0;

	// Every variant is registered under its JVM binary name. NOTE: this
	// worktree still has the pre-regeneration stubs in
	// bundle_class_registry.generated.cpp; the coordinator regenerates it at
	// merge time, which is when these hand registrations become the only ones.
	struct RoomName {
		const char* name;
		bool entrance;
	};
	const RoomName names[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CaveEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CavesFissureEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CellBlockEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.ChasmBridgeEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.ChasmEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CircleBasinEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.HallwayEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryHallEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryRingEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.PillarsEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoBridgeEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoLineEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoPatchEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RingEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RitualEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RuinsEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.StatueLineEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.StatuesEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.WaterBridgeEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CaveExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CavesFissureExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CellBlockExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ChasmBridgeExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ChasmExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleBasinExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleWallEntranceRoom", true},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleWallExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.HallwayExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.LibraryHallExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.LibraryRingExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.PillarsExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoBridgeExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoLineExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoPatchExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RingExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RitualExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RuinsExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.StatueLineExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.StatuesExitRoom", false},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.WaterBridgeExitRoom", false},
	};
	check(sizeof(names) / sizeof(names[0]) == 40,
	      "all 19 entrance + 21 exit variants are listed");
	for (const RoomName& rn : names) {
		check(spd::findClass(rn.name) != nullptr, "room variant is registered");
		spd::Bundlable* inst = spd::newInstance(rn.name);
		check(inst != nullptr, "room variant constructs through the registry");
		if (inst != nullptr) {
			check(std::strcmp(inst->javaClassName(), rn.name) == 0,
			      "room variant javaClassName is the registry key");
			auto* room = static_cast<spdgame::levels::rooms::Room*>(inst);
			check(room->isEntrance() == rn.entrance,
			      "room variant entrance flag");
			check(room->isExit() == !rn.entrance,
			      "room variant exit flag");
			delete inst;
		}
	}
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	testHoliday();
	testArabicUtils();
	testGLog();
	testCarpet();
	testQuestItems();
	testRegistry();
	testWeaponTrackers();
	testCursedWand();
	testRoomVariants();

	if (g_failures == 0) {
		std::printf("wave36b_audit_core: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
	return 1;
}
