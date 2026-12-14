// Semantics tests for the level-painter port that a golden map cannot state
// directly: hidden-door chance math, the tutorial door seam, Patch's edge
// fills and determinism, the DungeonTileSheet predicates, the -fno-rtti
// isInstanceOf chain, and Door type monotonicity.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

template <class A, class B>
void checkEq(const A& got, const B& want, const char* what) {
	++g_checks;
	if (!(got == want)) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// A room with no painter behaviour beyond marking its doors REGULAR, the way
// every standard room's paint() does.
class PlainRoom : public rooms::Room {
public:
	bool entrance = false;

	bool isEntrance() const override { return entrance; }

	void paint(levels::Level& level) override {
		(void)level;
		for (const spd::Ref<Door>& door : connected.values()) {
			door->set(Door::Type::REGULAR);
		}
	}

	const char* javaClassName() const override { return "com.test.PlainRoom"; }
};

// Exposes the protected painter internals the semantic checks need.
class ExposedPainter : public painters::RegularPainter {
public:
	using painters::RegularPainter::paintDoors;

protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& rooms) override {
		(void)level;
		(void)rooms;
	}
};

// Runs one connected pair of PlainRooms through the regular painter with a
// fixed seed and returns the door cell's terrain.
int paintOneDoor(bool entrance, bool intro) {
	watabou::Random::pushGenerator(0xD00D);

	PlainRoom a;
	PlainRoom b;
	a.set(0, 0, 5, 5);
	b.set(5, 0, 10, 5);
	a.entrance = entrance;
	a.connect(b);

	spd::ArrayList<rooms::Room*> list;
	list.add(&a);
	list.add(&b);

	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;

	painters::RegularPainter::setIntroProvider(
		intro ? []() { return true; } : nullptr);

	ExposedPainter p;
	testpainters::TestLevel level;
	level.makeLevel(20, 20);
	p.paint(level, list);

	const spd::Ref<rooms::Room::Door> door = a.connected.get(&b);
	const int cell = door->x + door->y * level.width();
	const int terrain = level.map[static_cast<size_t>(cell)];

	watabou::Random::popGenerator();
	painters::RegularPainter::setIntroProvider(nullptr);
	return terrain;
}

void hiddenDoorChanceChecks() {
	ExposedPainter p;
	testpainters::TestLevel level;
	level.makeLevel(10, 10);

	spdn::Dungeon::depth = 1;
	level.feeling = levels::Level::Feeling::NONE;
	checkEq(p.hiddenDoorChance(level), 0.0f, "depth 1 has no hidden doors");

	spdn::Dungeon::depth = 10;
	checkEq(p.hiddenDoorChance(level), 0.5f, "depth 10 is 10/20");

	spdn::Dungeon::depth = 25;
	checkEq(p.hiddenDoorChance(level), 1.0f, "chance caps at 1");

	spdn::Dungeon::depth = 25;
	level.feeling = levels::Level::Feeling::SECRETS;
	checkEq(p.hiddenDoorChance(level), 0.75f,
	        "secrets feeling pulls toward 50%");

	level.feeling = levels::Level::Feeling::NONE;
	spdn::Dungeon::depth = 1;
}

void tutorialDoorSeam() {
	// depth 1: hidden chance is 0, so the door is UNLOCKED; the tutorial seam
	// then turns an entrance door HIDDEN.
	checkEq(paintOneDoor(true, true), levels::Terrain::SECRET_DOOR,
	        "intro tutorial hides the entrance door");
	checkEq(paintOneDoor(true, false), levels::Terrain::DOOR,
	        "no intro leaves the entrance door unlocked");
	checkEq(paintOneDoor(false, true), levels::Terrain::DOOR,
	        "non-entrance rooms are untouched by the tutorial seam");
}

void patchChecks() {
	const watabou::BoolArray none =
		levels::Patch::generate(10, 10, 0.0f, 3, true);
	checkEq(none.size(), size_t(100), "patch keeps w*h entries");
	bool any = false;
	for (const uint8_t v : none) any = any || v != 0;
	check(!any, "fill 0 yields no cells");

	const watabou::BoolArray all =
		levels::Patch::generate(10, 10, 1.0f, 3, true);
	any = false;
	for (const uint8_t v : all) any = any || v == 0;
	check(!any, "fill 1 yields every cell");

	// Determinism: the same seed and arguments give the same patch.
	watabou::Random::pushGenerator(42);
	const watabou::BoolArray a =
		levels::Patch::generate(12, 9, 0.3f, 3, true);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(42);
	const watabou::BoolArray b =
		levels::Patch::generate(12, 9, 0.3f, 3, true);
	watabou::Random::popGenerator();
	check(a == b, "patch is deterministic for a fixed seed");
}

void tileSheetChecks() {
	using spdn::tiles::DungeonTileSheet;
	check(DungeonTileSheet::floorTile(levels::Terrain::WATER),
	      "water is a floor tile");
	check(DungeonTileSheet::floorTile(levels::Terrain::EMPTY),
	      "empty is a floor tile");
	check(DungeonTileSheet::floorTile(levels::Terrain::ENTRANCE_SP),
	      "entrance_sp is a floor tile");
	check(!DungeonTileSheet::floorTile(levels::Terrain::WALL),
	      "wall is not a floor tile");
	check(!DungeonTileSheet::floorTile(levels::Terrain::LOCKED_EXIT),
	      "locked exit's visual id is above CHASM");

	check(DungeonTileSheet::wallStitcheable(levels::Terrain::WALL),
	      "wall is stitcheable");
	check(DungeonTileSheet::wallStitcheable(DungeonTileSheet::NULL_TILE),
	      "null tile is stitcheable");
	check(!DungeonTileSheet::wallStitcheable(levels::Terrain::EMPTY),
	      "empty is not stitcheable");
}

void isInstanceOfChecks() {
	standard::EmptyRoom r;
	check(r.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "a standard room is a StandardRoom");
	check(r.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room"),
	      "a standard room is a Room");
	check(!r.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	          "SpecialRoom"),
	      "a standard room is not a SpecialRoom");

	PlainRoom plain;
	check(plain.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room"),
	      "a plain room is a Room");
	check(!plain.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "a plain room is not a StandardRoom");
}

void emptyLevelPaint() {
	ExposedPainter p;
	testpainters::TestLevel level;  // length 0
	check(!p.paint(level), "no-rooms paint on an empty level returns false");
}

void doorTypeChecks() {
	rooms::Room::Door d;
	checkEq(d.type, rooms::Room::Door::Type::EMPTY, "door starts EMPTY");
	d.set(rooms::Room::Door::Type::REGULAR);
	checkEq(d.type, rooms::Room::Door::Type::REGULAR, "door type increases");
	d.set(rooms::Room::Door::Type::EMPTY);
	checkEq(d.type, rooms::Room::Door::Type::REGULAR,
	        "door type never decreases");
	d.lockTypeChanges(true);
	d.set(rooms::Room::Door::Type::LOCKED);
	checkEq(d.type, rooms::Room::Door::Type::REGULAR,
	        "locked door type ignores further changes");
}

}  // namespace

int main() {
	hiddenDoorChanceChecks();
	tutorialDoorSeam();
	patchChecks();
	tileSheetChecks();
	isInstanceOfChecks();
	emptyLevelPaint();
	doorTypeChecks();

	if (g_failures == 0) {
		std::printf("test_painters: all %d checks passed\n", g_checks);
		return 0;
	}
	std::printf("test_painters: %d of %d checks FAILED\n", g_failures, g_checks);
	return 1;
}
