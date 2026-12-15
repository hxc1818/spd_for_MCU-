// Headless test for the 13 concrete secret rooms (wave 33B).
//
// WHAT THIS PINS
//   * Construction, javaClassName() and the -fno-rtti isInstanceOf() chain
//     (own name -> SecretRoom -> SpecialRoom -> Room) for every room.
//   * Registration: each room's exact dotted name resolves through
//     spd::findClass() and its factory builds an object of that name. (Before
//     central integration the registry only holds the generated stub, whose
//     factory aborts with the Java name; the test is meant to run once the
//     sources are linked in.)
//   * minWidth()/maxWidth()/minHeight()/maxHeight() for every room.
//   * The headless-safe behaviour that was ported: the canPlace* overrides,
//     SecretWellRoom's corner-refusing canConnect(Point), RatKingRoom's
//     canConnect(Room) exclusion of the sewer boss entrance, and the nested
//     RatKingRoom CustomTilemaps (rect + Bundle round-trip, examine-text
//     branches).
//
// No gtest: plain checks, nonzero exit on failure (tests/rooms/test_room.cpp
// style).

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/RatKingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretArtilleryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretChestChasmRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretGardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoneypotRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLaboratoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLarderRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretMazeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRunestoneRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretSummoningRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretWellRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/Point.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace secret = rooms::secret;
namespace special = rooms::special;
namespace sewerboss = rooms::sewerboss;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;

constexpr const char* kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";

constexpr const char* kRatKingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.RatKingRoom";
constexpr const char* kArtilleryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretArtilleryRoom";
constexpr const char* kChestChasmName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretChestChasmRoom";
constexpr const char* kGardenName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretGardenRoom";
constexpr const char* kHoardName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoardRoom";
constexpr const char* kHoneypotName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoneypotRoom";
constexpr const char* kLaboratoryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLaboratoryRoom";
constexpr const char* kLarderName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLarderRoom";
constexpr const char* kLibraryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLibraryRoom";
constexpr const char* kMazeName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretMazeRoom";
constexpr const char* kRunestoneName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretRunestoneRoom";
constexpr const char* kSummoningName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretSummoningRoom";
constexpr const char* kWellName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretWellRoom";

constexpr const char* kNestedDecoName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingRoomDeco";
constexpr const char* kNestedStatuesName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$RatKingStatues";
constexpr const char* kNestedOverhangName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"RatKingRoom$StatueOverhang";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

// ------------------------------------------------------------------ helpers

// One room's identity: its own name, then the whole base chain, and not a
// sibling.
template <class T>
void checkIdentity(const char* name, const char* siblingName) {
	T room;
	check(std::strcmp(room.javaClassName(), name) == 0,
	      std::string(name) + ": javaClassName");
	check(room.isInstanceOf(name), std::string(name) + ": isInstanceOf self");
	check(room.isInstanceOf(secret::SecretRoom::JAVA_CLASS_NAME),
	      std::string(name) + ": is a SecretRoom");
	check(room.isInstanceOf(special::SpecialRoom::JAVA_CLASS_NAME),
	      std::string(name) + ": is a SpecialRoom");
	check(room.isInstanceOf(kRoomName), std::string(name) + ": is a Room");
	check(!room.isInstanceOf(siblingName),
	      std::string(name) + ": is not a sibling");
}

template <class T>
void checkSize(int minW, int maxW, int minH, int maxH, const char* what) {
	T room;
	checkEq(room.minWidth(), minW, std::string(what) + ": minWidth");
	checkEq(room.maxWidth(), maxW, std::string(what) + ": maxWidth");
	checkEq(room.minHeight(), minH, std::string(what) + ": minHeight");
	checkEq(room.maxHeight(), maxH, std::string(what) + ": maxHeight");
}

// The registry entry exists AND its factory really builds the room (the
// generated stub for an unported class aborts loudly, so this is the check
// that the SPD_REGISTER_CLASS wiring landed).
void checkRegistered(const char* name) {
	const spd::Class* const cls = spd::findClass(name);
	check(cls != nullptr, std::string(name) + ": findClass");
	if (cls == nullptr) return;
	const spd::Ref<spd::Bundlable> built(cls->factory());
	check(built != nullptr && std::strcmp(built->javaClassName(), name) == 0,
	      std::string(name) + ": factory builds the class");
}

// Bundle round trip for a Room: geometry (and SpecialRoom's entrance key,
// when present) survives store -> restore into a fresh object.
template <class T>
void checkRoomBundleRoundTrip(const char* what) {
	T room;
	room.set(1, 2, 6, 7);
	spd::Bundle bundle;
	room.storeInBundle(bundle);
	T restored;
	restored.restoreFromBundle(bundle);
	checkEq(restored.left, 1, std::string(what) + ": left round-trip");
	checkEq(restored.top, 2, std::string(what) + ": top round-trip");
	checkEq(restored.right, 6, std::string(what) + ": right round-trip");
	checkEq(restored.bottom, 7, std::string(what) + ": bottom round-trip");
}

// Same for a CustomTilemap (the nested RatKingRoom classes).
template <class T>
void checkTilemapBundleRoundTrip(const char* what) {
	T tilemap;
	tilemap.setRect(3, 4, 5, 6);
	spd::Bundle bundle;
	tilemap.storeInBundle(bundle);
	T restored;
	restored.restoreFromBundle(bundle);
	checkEq(restored.tileX, 3, std::string(what) + ": tileX round-trip");
	checkEq(restored.tileY, 4, std::string(what) + ": tileY round-trip");
	checkEq(restored.tileW, 5, std::string(what) + ": tileW round-trip");
	checkEq(restored.tileH, 6, std::string(what) + ": tileH round-trip");
}

// -------------------------------------------------------------- the tests

void testIdentities() {
	checkIdentity<secret::RatKingRoom>(kRatKingName, kWellName);
	checkIdentity<secret::SecretArtilleryRoom>(kArtilleryName, kWellName);
	checkIdentity<secret::SecretChestChasmRoom>(kChestChasmName, kWellName);
	checkIdentity<secret::SecretGardenRoom>(kGardenName, kWellName);
	checkIdentity<secret::SecretHoardRoom>(kHoardName, kWellName);
	checkIdentity<secret::SecretHoneypotRoom>(kHoneypotName, kWellName);
	checkIdentity<secret::SecretLaboratoryRoom>(kLaboratoryName, kWellName);
	checkIdentity<secret::SecretLarderRoom>(kLarderName, kWellName);
	checkIdentity<secret::SecretLibraryRoom>(kLibraryName, kWellName);
	checkIdentity<secret::SecretMazeRoom>(kMazeName, kWellName);
	checkIdentity<secret::SecretRunestoneRoom>(kRunestoneName, kWellName);
	checkIdentity<secret::SecretSummoningRoom>(kSummoningName, kWellName);
	checkIdentity<secret::SecretWellRoom>(kWellName, kGardenName);

	// A SecretRoom is not a concrete sibling, and a plain special room is not
	// a secret room.
	secret::SecretWellRoom well;
	check(!well.isInstanceOf(kRatKingName), "well is not a RatKingRoom");
}

void testRegistration() {
	checkRegistered(kRatKingName);
	checkRegistered(kArtilleryName);
	checkRegistered(kChestChasmName);
	checkRegistered(kGardenName);
	checkRegistered(kHoardName);
	checkRegistered(kHoneypotName);
	checkRegistered(kLaboratoryName);
	checkRegistered(kLarderName);
	checkRegistered(kLibraryName);
	checkRegistered(kMazeName);
	checkRegistered(kRunestoneName);
	checkRegistered(kSummoningName);
	checkRegistered(kWellName);
}

void testSizes() {
	// SpecialRoom's 5..10 is the base for every room that does not override.
	checkSize<secret::RatKingRoom>(7, 7, 7, 7, "RatKingRoom");
	checkSize<secret::SecretArtilleryRoom>(5, 10, 5, 10, "SecretArtilleryRoom");
	checkSize<secret::SecretChestChasmRoom>(8, 9, 8, 9, "SecretChestChasmRoom");
	checkSize<secret::SecretGardenRoom>(5, 10, 5, 10, "SecretGardenRoom");
	checkSize<secret::SecretHoardRoom>(5, 10, 5, 10, "SecretHoardRoom");
	checkSize<secret::SecretHoneypotRoom>(5, 10, 5, 10, "SecretHoneypotRoom");
	checkSize<secret::SecretLaboratoryRoom>(5, 10, 5, 10,
	                                        "SecretLaboratoryRoom");
	checkSize<secret::SecretLarderRoom>(6, 10, 6, 10, "SecretLarderRoom");
	checkSize<secret::SecretLibraryRoom>(7, 10, 7, 10, "SecretLibraryRoom");
	checkSize<secret::SecretMazeRoom>(14, 18, 14, 18, "SecretMazeRoom");
	checkSize<secret::SecretRunestoneRoom>(5, 10, 5, 10, "SecretRunestoneRoom");
	checkSize<secret::SecretSummoningRoom>(5, 8, 5, 8, "SecretSummoningRoom");
	checkSize<secret::SecretWellRoom>(5, 10, 5, 10, "SecretWellRoom");
}

void testBundleRoundTrips() {
	checkRoomBundleRoundTrip<secret::RatKingRoom>("RatKingRoom");
	checkRoomBundleRoundTrip<secret::SecretArtilleryRoom>("SecretArtilleryRoom");
	checkRoomBundleRoundTrip<secret::SecretChestChasmRoom>(
		"SecretChestChasmRoom");
	checkRoomBundleRoundTrip<secret::SecretGardenRoom>("SecretGardenRoom");
	checkRoomBundleRoundTrip<secret::SecretHoardRoom>("SecretHoardRoom");
	checkRoomBundleRoundTrip<secret::SecretHoneypotRoom>("SecretHoneypotRoom");
	checkRoomBundleRoundTrip<secret::SecretLaboratoryRoom>(
		"SecretLaboratoryRoom");
	checkRoomBundleRoundTrip<secret::SecretLarderRoom>("SecretLarderRoom");
	checkRoomBundleRoundTrip<secret::SecretLibraryRoom>("SecretLibraryRoom");
	checkRoomBundleRoundTrip<secret::SecretMazeRoom>("SecretMazeRoom");
	checkRoomBundleRoundTrip<secret::SecretRunestoneRoom>("SecretRunestoneRoom");
	checkRoomBundleRoundTrip<secret::SecretSummoningRoom>(
		"SecretSummoningRoom");
	checkRoomBundleRoundTrip<secret::SecretWellRoom>("SecretWellRoom");

	checkTilemapBundleRoundTrip<secret::RatKingRoom::RatKingRoomDeco>(
		"RatKingRoomDeco");
	checkTilemapBundleRoundTrip<secret::RatKingRoom::RatKingStatues>(
		"RatKingStatues");
	checkTilemapBundleRoundTrip<secret::RatKingRoom::StatueOverhang>(
		"StatueOverhang");
}

void testCanPlaceOverrides() {
	const Point p(3, 3);

	secret::RatKingRoom rat;
	check(!rat.canPlaceWater(p), "RatKingRoom refuses water");
	check(!rat.canPlaceGrass(p), "RatKingRoom refuses grass");
	check(!rat.canPlaceTrap(p), "RatKingRoom refuses traps");

	secret::SecretRunestoneRoom rune;
	check(!rune.canPlaceWater(p), "SecretRunestoneRoom refuses water");
	check(!rune.canPlaceGrass(p), "SecretRunestoneRoom refuses grass");

	secret::SecretHoardRoom hoard;
	check(!hoard.canPlaceTrap(p), "SecretHoardRoom refuses traps");

	// The base still allows what the room did not override.
	secret::SecretWellRoom well;
	check(well.canPlaceWater(p), "SecretWellRoom allows water");
	check(well.canPlaceTrap(p), "SecretWellRoom allows traps");
}

void testCanConnect() {
	// SecretWellRoom refuses connections next to the corners.
	secret::SecretWellRoom well;
	well.set(0, 0, 6, 6);
	const Point corner(0, 0);
	const Point edgeMiddle(0, 3);
	// Java's Room.canConnect(Point) is "(on a vertical edge) != (on a
	// horizontal edge)", so a corner -- on two edges at once -- is refused.
	check(!well.Room::canConnect(corner), "a corner is not on one edge");
	check(!well.canConnect(corner), "well refuses a corner connection");
	check(well.canConnect(edgeMiddle), "well accepts a middle connection");

	// RatKingRoom never connects to the sewer boss entrance, even when the
	// geometry alone would allow it.
	secret::RatKingRoom rat;
	rat.set(0, 0, 4, 4);
	sewerboss::SewerBossEntranceRoom sewerEntrance;
	sewerEntrance.set(4, 0, 8, 4);
	check(rat.Room::canConnect(sewerEntrance),
	      "geometry alone would connect the two");
	check(!rat.canConnect(sewerEntrance),
	      "RatKingRoom refuses the sewer boss entrance");

	// A plain neighbour is accepted (the same geometry, different class).
	secret::SecretGardenRoom garden;
	garden.set(4, 0, 8, 4);
	check(rat.canConnect(garden), "RatKingRoom accepts a plain neighbour");
}

void testRunestoneCanPlaceCharacter() {
	secret::SecretRunestoneRoom rune;
	rune.set(2, 2, 8, 8);

	testrooms::TestLevel level;
	level.makeLevel(20, 20);

	const Point inner(4, 4);
	const int cell = level.pointToCell(inner);
	level.map[static_cast<size_t>(cell)] = levels::Terrain::EMPTY;
	check(rune.canPlaceCharacter(inner, level),
	      "can place a char on a plain floor cell");
	level.map[static_cast<size_t>(cell)] = levels::Terrain::EMPTY_SP;
	check(!rune.canPlaceCharacter(inner, level),
	      "cannot place a char on the EMPTY_SP half");
	const Point outside(1, 1);
	check(!rune.canPlaceCharacter(outside, level),
	      "cannot place a char outside the room");
}

void testNestedRatKingTilemaps() {
	secret::RatKingRoom::RatKingRoomDeco deco;
	deco.setRect(3, 4, 5, 6);
	checkEq(deco.tileX, 3, "deco tileX");
	checkEq(deco.tileY, 4, "deco tileY");
	checkEq(deco.tileW, 5, "deco tileW");
	checkEq(deco.tileH, 6, "deco tileH");
	check(std::strcmp(deco.javaClassName(), kNestedDecoName) == 0,
	      "deco javaClassName");

	secret::RatKingRoom::RatKingStatues statues;
	check(std::strcmp(statues.javaClassName(), kNestedStatuesName) == 0,
	      "statues javaClassName");
	secret::RatKingRoom::StatueOverhang overhang;
	check(std::strcmp(overhang.javaClassName(), kNestedOverhangName) == 0,
	      "overhang javaClassName");

	// name()/desc() branch on Dungeon.level.map; a level is needed.
	const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;
	const spd::Ref<testrooms::TestLevel> level =
		spd::makeRef<testrooms::TestLevel>();
	level->makeLevel(12, 12);
	spdn::Dungeon::level = level;

	secret::RatKingRoom::RatKingRoomDeco text;
	text.setRect(0, 0, 6, 6);
	const int centerCell = 2 + 2 * level->width();

	level->map[static_cast<size_t>(centerCell)] = levels::Terrain::CUSTOM_DECO;
	check(text.name(2, 2) != nullptr, "statue name is a message");
	check(text.desc(2, 2) != nullptr, "statue desc is a message");

	level->map[static_cast<size_t>(centerCell)] = levels::Terrain::EMPTY;
	check(text.name(2, 2) != nullptr, "pillow name is a message");
	check(text.desc(2, 2) != nullptr, "pillow desc is a message");

	// Any other cell falls through to CustomTilemap's null.
	check(text.name(1, 1) == nullptr, "other name is null");
	check(text.desc(1, 1) == nullptr, "other desc is null");

	spdn::Dungeon::level = oldLevel;
}

// ---------------------------------------------------------------------------
// Exact registry literals.
//
// Both the generated table and the SPD_REGISTER_CLASS entries run at
// static-init time, and registration order between translation units is
// unspecified, so the shared registry cannot pin a literal deterministically.
// Clearing it first and re-registering from the literals below does: each
// literal must be unique and its factory must build a class that reports the
// same name.
// ---------------------------------------------------------------------------

template <class T>
void registerLiteral(const char* name) {
	check(spd::registerClassWithFactory(
	          name, []() -> spd::Bundlable* { return new T(); }),
	      std::string(name) + ": literal registers");
}

void checkLiteralFactory(const char* name) {
	const spd::Class* const cls = spd::findClass(name);
	check(cls != nullptr, std::string(name) + ": literal resolves");
	if (cls == nullptr) return;
	const spd::Ref<spd::Bundlable> built(cls->factory());
	check(built != nullptr && std::strcmp(built->javaClassName(), name) == 0,
	      std::string(name) + ": literal factory builds the class");
}

void testRegistryLiterals() {
	spd::clearClassRegistryForTest();

	registerLiteral<secret::RatKingRoom>(kRatKingName);
	registerLiteral<secret::SecretArtilleryRoom>(kArtilleryName);
	registerLiteral<secret::SecretChestChasmRoom>(kChestChasmName);
	registerLiteral<secret::SecretGardenRoom>(kGardenName);
	registerLiteral<secret::SecretHoardRoom>(kHoardName);
	registerLiteral<secret::SecretHoneypotRoom>(kHoneypotName);
	registerLiteral<secret::SecretLaboratoryRoom>(kLaboratoryName);
	registerLiteral<secret::SecretLarderRoom>(kLarderName);
	registerLiteral<secret::SecretLibraryRoom>(kLibraryName);
	registerLiteral<secret::SecretMazeRoom>(kMazeName);
	registerLiteral<secret::SecretRunestoneRoom>(kRunestoneName);
	registerLiteral<secret::SecretSummoningRoom>(kSummoningName);
	registerLiteral<secret::SecretWellRoom>(kWellName);
	registerLiteral<secret::RatKingRoom::RatKingRoomDeco>(kNestedDecoName);
	registerLiteral<secret::RatKingRoom::RatKingStatues>(kNestedStatuesName);
	registerLiteral<secret::RatKingRoom::StatueOverhang>(kNestedOverhangName);

	checkLiteralFactory(kRatKingName);
	checkLiteralFactory(kArtilleryName);
	checkLiteralFactory(kChestChasmName);
	checkLiteralFactory(kGardenName);
	checkLiteralFactory(kHoardName);
	checkLiteralFactory(kHoneypotName);
	checkLiteralFactory(kLaboratoryName);
	checkLiteralFactory(kLarderName);
	checkLiteralFactory(kLibraryName);
	checkLiteralFactory(kMazeName);
	checkLiteralFactory(kRunestoneName);
	checkLiteralFactory(kSummoningName);
	checkLiteralFactory(kWellName);
	checkLiteralFactory(kNestedDecoName);
	checkLiteralFactory(kNestedStatuesName);
	checkLiteralFactory(kNestedOverhangName);
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see (same anchor as
	// tests/levels/test_special_secret_rooms.cpp).
	(void)spd::registeredClassCount();

	testIdentities();
	testRegistration();
	testSizes();
	testBundleRoundTrips();
	testCanPlaceOverrides();
	testCanConnect();
	testRunestoneCanPlaceCharacter();
	testNestedRatKingTilemaps();
	// Last: it clears the shared class registry on purpose.
	testRegistryLiterals();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
