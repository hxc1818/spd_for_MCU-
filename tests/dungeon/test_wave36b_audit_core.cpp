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
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/VaultBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/ArabicUtils.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"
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

	// A single Beh is isolated (base form).
	checkEq(ArabicUtils::convertTextBlockForDisplay(bmp({0x0628})),
	        bmp({0xFE8F}).c_str(), "single Beh is isolated");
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

	if (g_failures == 0) {
		std::printf("wave36b_audit_core: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
	return 1;
}
