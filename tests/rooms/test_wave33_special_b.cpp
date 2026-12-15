// Headless test for the wave-33B special rooms (group B).
//
// WHAT THIS PINS
//   * Each room constructs, reports its exact JVM binary name through
//     javaClassName(), and answers the -fno-rtti isInstanceOf() chain
//     (itself -> SpecialRoom -> Room, never ShopRoom).
//   * Each room and each registered nested class is present in the class
//     registry (spd::findClass).
//   * The size limits Java overrides (Pit 6..9, Traps 6..8, Pool/Runestone 6,
//     Sacrifice/Sentry/ToxicGas 7) and the inherited 5..10 defaults.
//   * The headless-safe overrides: PitRoom's trap/grass refusals,
//     ToxicGasRoom's trap refusal and gas-aware character check (no gas on a
//     fresh level), SentryRoom's centre-door refusal, the nested ToxicVent's
//     decoration state and empty activate(), WellID's landmark name, and
//     Sentry's stats/immunities.
//   * An inherited Bundle round-trip of a room's geometry.
//
// Painting is deliberately not exercised: every paint() reaches Level::drop()
// or a Generator family that is still a loud stub in this build, which is the
// documented partial-port behaviour (see each room header).
//
// No gtest: plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PoolRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/RunestoneRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SacrificeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SentryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StatueRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StorageRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ToxicGasRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TrapsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TreasuryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/WeakFloorRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace special = rooms::special;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;

constexpr const char* kSpecialName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SpecialRoom";
constexpr const char* kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";
constexpr const char* kShopName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ShopRoom";

constexpr const char* kPitName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom";
constexpr const char* kPoolName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom";
constexpr const char* kRunestoneName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"RunestoneRoom";
constexpr const char* kSacrificeName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SacrificeRoom";
constexpr const char* kSentryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom";
constexpr const char* kSentryNestedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SentryRoom$Sentry";
constexpr const char* kStatueName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom";
constexpr const char* kStorageName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StorageRoom";
constexpr const char* kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom";
constexpr const char* kToxicGasSeedNestedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicGasSeed";
constexpr const char* kToxicVentNestedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicVent";
constexpr const char* kTrapsName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom";
constexpr const char* kTreasuryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"TreasuryRoom";
constexpr const char* kWeakFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom";
constexpr const char* kWellIDNestedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$WellID";
constexpr const char* kHiddenWellNestedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$HiddenWell";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got == nullptr ? "<null>" : got, want);
		++g_failures;
	}
}

// The registry entry must exist for every concrete class and nested class.
void checkRegistered(const char* name) {
	check(spd::findClass(name) != nullptr, name);
}

// The isInstanceOf chain every concrete room shares.
template <class T>
void checkRoomIdentity(T& room, const char* name) {
	checkStr(room.javaClassName(), name, "room javaClassName");
	check(room.isInstanceOf(name), "room is instance of itself");
	check(room.isInstanceOf(kSpecialName), "room is a SpecialRoom");
	check(room.isInstanceOf(kRoomName), "room is a Room");
	check(!room.isInstanceOf(kShopName), "room is not a ShopRoom");
}

void testRegistration() {
	checkRegistered(kPitName);
	checkRegistered(kPoolName);
	checkRegistered(kRunestoneName);
	checkRegistered(kSacrificeName);
	checkRegistered(kSentryName);
	checkRegistered(kSentryNestedName);
	checkRegistered(kStatueName);
	checkRegistered(kStorageName);
	checkRegistered(kToxicGasName);
	checkRegistered(kToxicGasSeedNestedName);
	checkRegistered(kToxicVentNestedName);
	checkRegistered(kTrapsName);
	checkRegistered(kTreasuryName);
	checkRegistered(kWeakFloorName);
	checkRegistered(kWellIDNestedName);
}

void testIdentities() {
	special::PitRoom pit;
	checkRoomIdentity(pit, kPitName);

	special::PoolRoom pool;
	checkRoomIdentity(pool, kPoolName);

	special::RunestoneRoom runestone;
	checkRoomIdentity(runestone, kRunestoneName);

	special::SacrificeRoom sacrifice;
	checkRoomIdentity(sacrifice, kSacrificeName);

	special::SentryRoom sentryRoom;
	checkRoomIdentity(sentryRoom, kSentryName);

	special::StatueRoom statue;
	checkRoomIdentity(statue, kStatueName);

	special::StorageRoom storage;
	checkRoomIdentity(storage, kStorageName);

	special::ToxicGasRoom toxic;
	checkRoomIdentity(toxic, kToxicGasName);

	special::TrapsRoom traps;
	checkRoomIdentity(traps, kTrapsName);

	special::TreasuryRoom treasury;
	checkRoomIdentity(treasury, kTreasuryName);

	special::WeakFloorRoom weakFloor;
	checkRoomIdentity(weakFloor, kWeakFloorName);
}

void testSizeLimits() {
	{
		special::PitRoom room;
		checkEq(room.minWidth(), 6, "PitRoom minWidth");
		checkEq(room.maxWidth(), 9, "PitRoom maxWidth");
		checkEq(room.minHeight(), 6, "PitRoom minHeight");
		checkEq(room.maxHeight(), 9, "PitRoom maxHeight");
	}
	{
		special::PoolRoom room;
		checkEq(room.minWidth(), 6, "PoolRoom minWidth");
		checkEq(room.minHeight(), 6, "PoolRoom minHeight");
		checkEq(room.maxWidth(), 10, "PoolRoom inherits maxWidth");
		checkEq(room.maxHeight(), 10, "PoolRoom inherits maxHeight");
	}
	{
		special::RunestoneRoom room;
		checkEq(room.minWidth(), 6, "RunestoneRoom minWidth");
		checkEq(room.minHeight(), 6, "RunestoneRoom minHeight");
	}
	{
		special::SacrificeRoom room;
		checkEq(room.minWidth(), 7, "SacrificeRoom minWidth");
		checkEq(room.minHeight(), 7, "SacrificeRoom minHeight");
	}
	{
		special::SentryRoom room;
		checkEq(room.minWidth(), 7, "SentryRoom minWidth");
		checkEq(room.minHeight(), 7, "SentryRoom minHeight");
	}
	{
		special::StatueRoom room;
		checkEq(room.minWidth(), 5, "StatueRoom inherits minWidth");
		checkEq(room.maxWidth(), 10, "StatueRoom inherits maxWidth");
	}
	{
		special::StorageRoom room;
		checkEq(room.minWidth(), 5, "StorageRoom inherits minWidth");
		checkEq(room.maxWidth(), 10, "StorageRoom inherits maxWidth");
	}
	{
		special::ToxicGasRoom room;
		checkEq(room.minWidth(), 7, "ToxicGasRoom minWidth");
		checkEq(room.minHeight(), 7, "ToxicGasRoom minHeight");
	}
	{
		special::TrapsRoom room;
		checkEq(room.minWidth(), 6, "TrapsRoom minWidth");
		checkEq(room.maxWidth(), 8, "TrapsRoom maxWidth");
		checkEq(room.minHeight(), 6, "TrapsRoom minHeight");
		checkEq(room.maxHeight(), 8, "TrapsRoom maxHeight");
	}
	{
		special::TreasuryRoom room;
		checkEq(room.minWidth(), 5, "TreasuryRoom inherits minWidth");
		checkEq(room.maxWidth(), 10, "TreasuryRoom inherits maxWidth");
	}
	{
		special::WeakFloorRoom room;
		checkEq(room.minWidth(), 5, "WeakFloorRoom inherits minWidth");
		checkEq(room.maxWidth(), 10, "WeakFloorRoom inherits maxWidth");
	}
}

void testPlacementOverrides() {
	special::PitRoom pit;
	check(!pit.canPlaceTrap(Point(1, 1)), "PitRoom refuses traps");
	check(!pit.canPlaceGrass(Point(1, 1)), "PitRoom refuses grass");

	special::ToxicGasRoom toxic;
	check(!toxic.canPlaceTrap(Point(1, 1)), "ToxicGasRoom refuses traps");

	// No ToxicGas blob on a fresh level: every interior point is placeable.
	testrooms::TestLevel level;
	level.makeLevel(20, 20);
	toxic.set(1, 1, 18, 18);
	check(toxic.canPlaceCharacter(Point(5, 5), level),
	      "ToxicGasRoom allows a character with no gas");
	check(!toxic.canPlaceCharacter(Point(0, 0), level),
	      "ToxicGasRoom keeps Room's inside() check");
}

void testSentryRoom() {
	special::SentryRoom room;
	room.set(0, 0, 4, 4);  // 5x5, odd width and height, center (2,2)

	check(!room.canConnect(Point(2, 0)),
	      "SentryRoom refuses a door at the centre column");
	check(!room.canConnect(Point(0, 2)),
	      "SentryRoom refuses a door at the centre row");
	check(room.canConnect(Point(1, 0)),
	      "SentryRoom allows an off-centre top door");
	check(!room.canConnect(Point(2, 2)),
	      "SentryRoom keeps Room's perimeter check");

	special::SentryRoom::Sentry sentry;
	checkStr(sentry.javaClassName(), kSentryNestedName, "Sentry class name");
	check(sentry.properties().contains(spdn::actors::Char::Property::IMMOVABLE),
	      "Sentry is immovable");
	checkEq(sentry.attackSkill(nullptr), 20 + spdn::Dungeon::depth * 2,
	        "Sentry attackSkill");
	checkEq(sentry.defenseSkill(nullptr),
	        spdn::actors::Char::INFINITE_EVASION, "Sentry defenseSkill");
	check(sentry.reset(), "Sentry reset");
	check(sentry.interact(nullptr), "Sentry interact");
	check(!sentry.add(nullptr), "Sentry refuses buffs");
	sentry.damage(100, spdn::actors::Char::DamageSource("test"));
	checkEq(sentry.initialChargeDelay, 0, "Sentry initial delay default");
	checkEq(sentry.curChargeDelay, 0, "Sentry current delay default");
	check(sentry.room == nullptr, "Sentry room starts null");
}

void testNestedClasses() {
	// ToxicVent is decoration: black grill, never hidden, always inactive.
	special::ToxicGasRoom::ToxicVent vent;
	checkStr(vent.javaClassName(), kToxicVentNestedName, "ToxicVent name");
	check(vent.isInstanceOf(kToxicVentNestedName), "ToxicVent is itself");
	check(vent.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap"),
	      "ToxicVent is a Trap");
	checkEq(vent.color, levels::traps::Trap::BLACK, "ToxicVent colour");
	checkEq(vent.shape, levels::traps::Trap::GRILL, "ToxicVent shape");
	check(!vent.canBeHidden, "ToxicVent is never hidden");
	check(!vent.active, "ToxicVent is inactive");
	check(vent.messageClass() != nullptr, "ToxicVent message class");
	vent.activate();  // the empty body
	check(vent.desc().length() > 0, "ToxicVent desc is non-empty");

	special::ToxicGasRoom::ToxicGasSeed seed;
	checkStr(seed.javaClassName(), kToxicGasSeedNestedName,
	         "ToxicGasSeed name");
	check(seed.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "ToxicGasSeed is a Blob");

	// WellID: the landmark enum is unported, so the dotted constant name is
	// the faithful answer.
	special::WeakFloorRoom::WellID well;
	checkStr(well.javaClassName(), kWellIDNestedName, "WellID name");
	checkStr(well.landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark."
	         "DISTANT_WELL",
	         "WellID landmark name");

	// HiddenWell is a tilemap helper (deliberately unregistered) but names
	// itself and keeps Java's 1x1 tile size.
	special::WeakFloorRoom::HiddenWell hidden;
	checkStr(hidden.javaClassName(), kHiddenWellNestedName, "HiddenWell name");
	checkEq(hidden.tileW, 1, "HiddenWell tileW");
	checkEq(hidden.tileH, 1, "HiddenWell tileH");
	check(hidden.name(0, 0) != nullptr, "HiddenWell name text");
	check(hidden.desc(0, 0) != nullptr, "HiddenWell desc text");
}

void testBundleRoundTrip() {
	special::PitRoom room;
	room.set(2, 3, 7, 9);

	spd::Bundle bundle;
	room.storeInBundle(bundle);

	special::PitRoom restored;
	restored.restoreFromBundle(bundle);
	checkEq(restored.left, 2, "PitRoom bundle left");
	checkEq(restored.top, 3, "PitRoom bundle top");
	checkEq(restored.right, 7, "PitRoom bundle right");
	checkEq(restored.bottom, 9, "PitRoom bundle bottom");
	check(restored.entrance() == nullptr, "PitRoom bundle keeps a null entrance");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	testRegistration();
	testIdentities();
	testSizeLimits();
	testPlacementOverrides();
	testSentryRoom();
	testNestedClasses();
	testBundleRoundTrip();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
