// Headless test for wave 33B's special rooms, group A.
//
// WHAT THIS PINS
//   * construction and javaClassName() of all 11 rooms;
//   * the -fno-rtti isInstanceOf chain for every room (own name ->
//     SpecialRoom -> Room) and for the nested MagicalFireRoom$EternalFire
//     (own name -> Blob);
//   * registry lookup (spd::findClass) for every room and both nested
//     classes. Instantiation through the registry is NOT tested: the generated
//     class table still carries unported stubs for these names at this commit
//     and registers them before this translation unit in link order, so
//     newInstance() would hit the stub until central integration regenerates
//     it (tools/gen_class_registry.py);
//   * size limits: the SpecialRoom default 5..10, CrystalChoice/CrystalPath/
//     MagicalFire's 7 minimum, CrystalVault's fixed 7x7;
//   * headless-safe behaviour: the canPlace* overrides, CrystalPath's
//     centre-only canConnect, and full paint() runs for DemonSpawnerRoom,
//     MagicWellRoom and GardenRoom (the three whose Java bodies only touch
//     ported state).
//
// No gtest: plain checks, nonzero exit on failure.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ArmoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CryptRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalChoiceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalPathRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalVaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/DemonSpawnerRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/GardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LaboratoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicWellRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace special = rooms::special;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;

constexpr const char* kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";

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

// One door on the room's edge, installed straight into `connected` (the same
// fixture tests/rooms/test_room.cpp uses). entrance() reads the first entry.
spd::Ref<rooms::Room::Door> connectDoor(rooms::Room& room,
                                       rooms::Room& peer, int x, int y) {
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(x, y);
	room.connected.put(&peer, door);
	return door;
}

// ------------------------------------------------------------------ tests

void testConstructionAndIdentity() {
	special::ArmoryRoom armory;
	special::CryptRoom crypt;
	special::CrystalChoiceRoom choice;
	special::CrystalPathRoom path;
	special::CrystalVaultRoom vault;
	special::DemonSpawnerRoom demon;
	special::GardenRoom garden;
	special::LaboratoryRoom lab;
	special::LibraryRoom library;
	special::MagicalFireRoom fire;
	special::MagicWellRoom well;

	struct Case {
		special::SpecialRoom* room;
		const char* name;
	};
	const Case cases[] = {
		{&armory, special::ArmoryRoom::JAVA_CLASS_NAME},
		{&crypt, special::CryptRoom::JAVA_CLASS_NAME},
		{&choice, special::CrystalChoiceRoom::JAVA_CLASS_NAME},
		{&path, special::CrystalPathRoom::JAVA_CLASS_NAME},
		{&vault, special::CrystalVaultRoom::JAVA_CLASS_NAME},
		{&demon, special::DemonSpawnerRoom::JAVA_CLASS_NAME},
		{&garden, special::GardenRoom::JAVA_CLASS_NAME},
		{&lab, special::LaboratoryRoom::JAVA_CLASS_NAME},
		{&library, special::LibraryRoom::JAVA_CLASS_NAME},
		{&fire, special::MagicalFireRoom::JAVA_CLASS_NAME},
		{&well, special::MagicWellRoom::JAVA_CLASS_NAME},
	};
	for (const Case& c : cases) {
		check(std::strcmp(c.room->javaClassName(), c.name) == 0,
		      "javaClassName is the Java class name");
		check(c.room->isInstanceOf(c.name), "isInstanceOf own class");
		check(c.room->isInstanceOf(special::SpecialRoom::JAVA_CLASS_NAME),
		      "isInstanceOf SpecialRoom");
		check(c.room->isInstanceOf(kRoomName), "isInstanceOf Room");
		check(!c.room->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
		          "secret.SecretRoom"),
		      "a special room is not a SecretRoom");
	}

	// Sibling classes are disjoint.
	check(!armory.isInstanceOf(special::CryptRoom::JAVA_CLASS_NAME),
	      "ArmoryRoom is not a CryptRoom");
	check(!crypt.isInstanceOf(special::ArmoryRoom::JAVA_CLASS_NAME),
	      "CryptRoom is not an ArmoryRoom");

	// Nested classes keep their binary names and base chains.
	special::MagicalFireRoom::EternalFire eternal;
	check(std::strcmp(eternal.javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
	                  "special.MagicalFireRoom$EternalFire") == 0,
	      "EternalFire binary name");
	check(eternal.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	          "MagicalFireRoom$EternalFire"),
	      "EternalFire isInstanceOf itself");
	check(eternal.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "EternalFire isInstanceOf Blob");

	special::DemonSpawnerRoom::CustomFloor customFloor;
	check(std::strcmp(customFloor.javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
	                  "special.DemonSpawnerRoom$CustomFloor") == 0,
	      "CustomFloor binary name");
}

void testRegistration() {
	// findClass() only: see the header note about the stale generated stubs.
	const char* const names[] = {
		special::ArmoryRoom::JAVA_CLASS_NAME,
		special::CryptRoom::JAVA_CLASS_NAME,
		special::CrystalChoiceRoom::JAVA_CLASS_NAME,
		special::CrystalPathRoom::JAVA_CLASS_NAME,
		special::CrystalVaultRoom::JAVA_CLASS_NAME,
		special::DemonSpawnerRoom::JAVA_CLASS_NAME,
		special::GardenRoom::JAVA_CLASS_NAME,
		special::LaboratoryRoom::JAVA_CLASS_NAME,
		special::LibraryRoom::JAVA_CLASS_NAME,
		special::MagicalFireRoom::JAVA_CLASS_NAME,
		special::MagicWellRoom::JAVA_CLASS_NAME,
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"MagicalFireRoom$EternalFire",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"DemonSpawnerRoom$CustomFloor",
	};
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr, "class registry has the name");
	}
}

void testSizeLimits() {
	// SpecialRoom's defaults, inherited by every room that does not override.
	{
		special::ArmoryRoom r;
		checkEq(r.minWidth(), 5, "ArmoryRoom minWidth");
		checkEq(r.maxWidth(), 10, "ArmoryRoom maxWidth");
		checkEq(r.minHeight(), 5, "ArmoryRoom minHeight");
		checkEq(r.maxHeight(), 10, "ArmoryRoom maxHeight");
	}
	{
		special::CryptRoom r;
		checkEq(r.minWidth(), 5, "CryptRoom minWidth");
		checkEq(r.maxHeight(), 10, "CryptRoom maxHeight");
	}
	{
		special::GardenRoom r;
		checkEq(r.minWidth(), 5, "GardenRoom minWidth");
		checkEq(r.maxWidth(), 10, "GardenRoom maxWidth");
	}
	{
		special::LibraryRoom r;
		checkEq(r.minWidth(), 5, "LibraryRoom minWidth");
		checkEq(r.maxWidth(), 10, "LibraryRoom maxWidth");
	}
	{
		special::LaboratoryRoom r;
		checkEq(r.minWidth(), 5, "LaboratoryRoom minWidth");
		checkEq(r.maxWidth(), 10, "LaboratoryRoom maxWidth");
	}
	{
		special::MagicWellRoom r;
		checkEq(r.minWidth(), 5, "MagicWellRoom minWidth");
		checkEq(r.maxWidth(), 10, "MagicWellRoom maxWidth");
	}
	{
		special::DemonSpawnerRoom r;
		checkEq(r.minWidth(), 5, "DemonSpawnerRoom minWidth");
		checkEq(r.maxWidth(), 10, "DemonSpawnerRoom maxWidth");
	}

	// The 7-minimum rooms.
	{
		special::CrystalChoiceRoom r;
		checkEq(r.minWidth(), 7, "CrystalChoiceRoom minWidth");
		checkEq(r.minHeight(), 7, "CrystalChoiceRoom minHeight");
		checkEq(r.maxWidth(), 10, "CrystalChoiceRoom maxWidth (inherited)");
		checkEq(r.maxHeight(), 10, "CrystalChoiceRoom maxHeight (inherited)");
	}
	{
		special::CrystalPathRoom r;
		checkEq(r.minWidth(), 7, "CrystalPathRoom minWidth");
		checkEq(r.minHeight(), 7, "CrystalPathRoom minHeight");
	}
	{
		special::MagicalFireRoom r;
		checkEq(r.minWidth(), 7, "MagicalFireRoom minWidth");
		checkEq(r.minHeight(), 7, "MagicalFireRoom minHeight");
	}

	// The fixed 7x7 vault.
	{
		special::CrystalVaultRoom r;
		checkEq(r.minWidth(), 7, "CrystalVaultRoom minWidth");
		checkEq(r.maxWidth(), 7, "CrystalVaultRoom maxWidth");
		checkEq(r.minHeight(), 7, "CrystalVaultRoom minHeight");
		checkEq(r.maxHeight(), 7, "CrystalVaultRoom maxHeight");
	}
}

void testPlacementOverrides() {
	const Point p(4, 4);

	{
		special::DemonSpawnerRoom r;
		check(!r.canPlaceTrap(p), "DemonSpawnerRoom refuses traps");
		check(!r.canPlaceWater(p), "DemonSpawnerRoom refuses water");
		check(!r.canPlaceGrass(p), "DemonSpawnerRoom refuses grass");
	}
	{
		special::CrystalPathRoom r;
		check(!r.canPlaceTrap(p), "CrystalPathRoom refuses traps");
		check(!r.canPlaceWater(p), "CrystalPathRoom refuses water");
		check(!r.canPlaceGrass(p), "CrystalPathRoom refuses grass");
	}
	{
		special::MagicalFireRoom r;
		check(!r.canPlaceGrass(p), "MagicalFireRoom refuses grass");
	}
}

void testCrystalPathCanConnect() {
	special::CrystalPathRoom r;
	r.set(1, 1, 7, 7);  // Room width/height 7

	// Centre of each edge is the only allowed door position.
	check(r.canConnect(Point(1, 4)), "left edge centre connects");
	check(r.canConnect(Point(7, 4)), "right edge centre connects");
	check(r.canConnect(Point(4, 1)), "top edge centre connects");
	check(r.canConnect(Point(4, 7)), "bottom edge centre connects");

	check(!r.canConnect(Point(1, 2)), "off-centre left edge refused");
	check(!r.canConnect(Point(2, 1)), "off-centre top edge refused");
	check(!r.canConnect(Point(7, 6)), "off-centre right edge refused");
	check(!r.canConnect(Point(6, 7)), "off-centre bottom edge refused");
	check(!r.canConnect(Point(1, 1)), "corner refused");
}

void testDemonSpawnerPaint() {
	testrooms::TestLevel level;
	level.makeLevel(20, 20);

	special::DemonSpawnerRoom room;
	room.set(2, 2, 8, 8);
	special::ArmoryRoom peer;
	const spd::Ref<rooms::Room::Door> door = connectDoor(room, peer, 2, 5);

	const int oldSpawners = spdn::Statistics::spawnersAlive;
	Random::pushGenerator(123);
	room.paint(level);
	Random::popGenerator();

	check(door->type == rooms::Room::Door::Type::UNLOCKED,
	      "DemonSpawnerRoom unlocks the door");
	checkEq(level.map[2 + 2 * 20], levels::Terrain::WALL,
	        "DemonSpawnerRoom walls its border");
	checkEq(level.map[3 + 3 * 20], levels::Terrain::EMPTY,
	        "DemonSpawnerRoom floors its interior");
	checkEq(level.mobs.size(), 1, "DemonSpawnerRoom adds one mob");
	checkEq(level.customTiles.size(), 1,
	        "DemonSpawnerRoom adds the custom floor");
	checkEq(spdn::Statistics::spawnersAlive, oldSpawners + 1,
	        "DemonSpawnerRoom counts the spawner");
	spdn::Statistics::spawnersAlive = oldSpawners;

	if (!level.mobs.isEmpty()) {
		const spd::Ref<spdn::actors::mobs::Mob> mob = *level.mobs.begin();
		// 7x7 room at (2,2)-(8,8): centre 5,5 -> cell 5 + 5*20.
		checkEq(mob->pos, 5 + 5 * 20, "spawner sits at the room centre");
	}
}

void testMagicWellPaint() {
	testrooms::TestLevel level;
	level.makeLevel(20, 20);

	special::MagicWellRoom room;
	room.set(2, 2, 8, 8);
	special::ArmoryRoom peer;
	const spd::Ref<rooms::Room::Door> door = connectDoor(room, peer, 2, 5);

	Random::pushGenerator(7);
	room.paint(level);
	Random::popGenerator();

	check(door->type == rooms::Room::Door::Type::LOCKED,
	      "MagicWellRoom locks the door");
	checkEq(level.blobs.size(), 1, "MagicWellRoom seeds one water blob");
	// 7x7 room at (2,2)-(8,8): centre 5,5 (both differences even).
	checkEq(level.map[5 + 5 * 20], levels::Terrain::WELL,
	        "MagicWellRoom puts a WELL at the centre");
}

void testGardenPaint() {
	testrooms::TestLevel level;
	level.makeLevel(20, 20);

	special::GardenRoom room;
	room.set(2, 2, 8, 8);
	special::ArmoryRoom peer;
	const spd::Ref<rooms::Room::Door> door = connectDoor(room, peer, 2, 5);

	Random::pushGenerator(11);
	room.paint(level);
	Random::popGenerator();

	check(door->type == rooms::Room::Door::Type::LOCKED,
	      "GardenRoom locks the door");
	checkEq(level.map[2 + 2 * 20], levels::Terrain::WALL,
	        "GardenRoom walls its border");
	checkEq(level.map[3 + 5 * 20], levels::Terrain::HIGH_GRASS,
	        "GardenRoom high-grass ring");
	checkEq(level.map[4 + 5 * 20], levels::Terrain::GRASS,
	        "GardenRoom grass interior");
	checkEq(level.blobs.size(), 1, "GardenRoom seeds the Foliage light");
}

void testEternalFireBasics() {
	special::MagicalFireRoom::EternalFire fire;
	// A fresh blob has volume 0: clear() is a no-op in Java and here.
	fire.clear(0);
	check(true, "EternalFire::clear on an empty blob does not crash");
}

}  // namespace

int main() {
	testConstructionAndIdentity();
	testRegistration();
	testSizeLimits();
	testPlacementOverrides();
	testCrystalPathCanConnect();
	testDemonSpawnerPaint();
	testMagicWellPaint();
	testGardenPaint();
	testEternalFireBasics();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
