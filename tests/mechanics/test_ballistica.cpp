// Unit tests for com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica.
//
// WHAT THIS PINS (Ballistica.java v4.0.3, 172 lines)
//  1. The collision constants keep Java's names, values and types (:42-51).
//  2. The Bresenham walk on an open map, exactly:
//       * horizontal (dx > dy branch): from (2,2) to (5,2) on 8x8 ->
//         [18,19,20,21,22] -- it keeps going to the last interior column;
//       * vertical (dy >= dx branch, stepA = stepY*w): (3,1) -> (3,5) ->
//         [11,19,27,35,43,51];
//       * diagonal (both steps): (1,1) -> (5,4) -> [9,18,27,28,37,46].
//     The sequences are the Java algorithm's, quirks included (a cell can
//     advance diagonally only after the `err` carry), so a "cleaner" rewrite
//     fails here.
//  3. path is the FULL path: tiles after the collision are kept (:33-34).
//  4. dist is the collision's index into path; with no collision it is the
//     last index and collisionPos is that cell (:63-71).
//  5. STOP_TARGET collides at the target, not before it.
//  6. STOP_SOLID:
//       * a hard wall (WALL/LOCKED_DOOR) collides with the PREVIOUS cell
//         (:119-126);
//       * a closed DOOR collides with the door cell itself (:130-136);
//       * IGNORE_SOFT_SOLID lets the bolt through a DOOR (:131-133).
//  7. STOP_CHARS collides on a char (Actor.findChar), never on the source
//     cell, and only when the mask asks.
//  8. A source outside insideMap() still yields path=[from], collision=from,
//     dist=0 (:67-71).
//  9. subPath(): inclusive slice, end clamped, and every out-of-range request
//     returns an empty list (Java's catch).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <optional>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace actors = game::actors;
namespace mechanics = game::mechanics;

using levels::Level;
using levels::Terrain;
using mechanics::Ballistica;

// The smallest concrete Level, same fixture shape as tests/dungeon/TestLevel.h
// (duplicated because check_includes forbids `../` includes across suites).
class TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.testmechanics.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A char that only exists so Actor.findChar() can report its cell.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testmechanics.TestChar";
	}
	bool act() override { return false; }
};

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
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got, want);
		++g_failures;
	}
}

void resetWorld() {
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	actors::Actor::clear();
}

int cell(int x, int y, int w) { return x + y * w; }

// 8x8 all-floor level, installed as Dungeon.level.
spd::Ref<TestLevel> makeOpenLevel(int w, int h) {
	spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = Terrain::EMPTY;
	}
	level->buildFlagMaps();
	game::Dungeon::level = level;
	return level;
}

void setTerrain(Level& level, int at, int32_t terrain) {
	level.map[static_cast<size_t>(at)] = terrain;
	level.buildFlagMaps();
}

void addCharAt(int at) {
	spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = at;
	actors::Actor::add(ch);
}

void checkCollision(const Ballistica& b, int want, const char* what) {
	check(b.collisionPos.has_value(), what);
	if (b.collisionPos.has_value()) {
		checkEq(*b.collisionPos, want, what);
	}
}

void checkPath(const Ballistica& b, std::initializer_list<int32_t> want,
               const char* what) {
	checkEq(b.path.size(), static_cast<long long>(want.size()), what);
	int i = 0;
	for (int32_t v : want) {
		if (i < b.path.size()) {
			checkEq(b.path.get(i), v, what);
		}
		++i;
	}
}

void checkList(const spd::ArrayList<int32_t>& got,
               std::initializer_list<int32_t> want, const char* what) {
	checkEq(got.size(), static_cast<long long>(want.size()), what);
	int i = 0;
	for (int32_t v : want) {
		if (i < got.size()) {
			checkEq(got.get(i), v, what);
		}
		++i;
	}
}

// ---------------------------------------------------------------------------

void testConstants() {
	checkEq(Ballistica::STOP_TARGET, 1, "STOP_TARGET == 1");
	checkEq(Ballistica::STOP_CHARS, 2, "STOP_CHARS == 2");
	checkEq(Ballistica::STOP_SOLID, 4, "STOP_SOLID == 4");
	checkEq(Ballistica::IGNORE_SOFT_SOLID, 8, "IGNORE_SOFT_SOLID == 8");
	checkEq(Ballistica::PROJECTILE,
	        Ballistica::STOP_TARGET | Ballistica::STOP_CHARS |
	            Ballistica::STOP_SOLID,
	        "PROJECTILE == 7");
	checkEq(Ballistica::MAGIC_BOLT,
	        Ballistica::STOP_CHARS | Ballistica::STOP_SOLID,
	        "MAGIC_BOLT == 6");
	checkEq(Ballistica::WONT_STOP, 0, "WONT_STOP == 0");
}

void testOpenTrajectory() {
	resetWorld();
	makeOpenLevel(8, 8);
	const int from = cell(2, 2, 8);
	const int to = cell(5, 2, 8);

	Ballistica b(from, to, Ballistica::WONT_STOP);
	check(b.sourcePos.has_value() && *b.sourcePos == from, "sourcePos == from");
	check(b.collisionProperties.has_value() &&
	          *b.collisionProperties == Ballistica::WONT_STOP,
	      "collisionProperties == params");
	checkPath(b, {18, 19, 20, 21, 22}, "WONT_STOP: full path to the map edge");
	checkCollision(b, 22, "WONT_STOP: collisionPos falls back to last cell");
	checkEq(b.dist, 4, "WONT_STOP: dist is the last index");
	checkEq(b.path.indexOf(*b.collisionPos), b.dist,
	        "dist == path.indexOf(collisionPos)");
}

void testStopTarget() {
	resetWorld();
	makeOpenLevel(8, 8);
	const int from = cell(2, 2, 8);
	const int to = cell(5, 2, 8);

	Ballistica b(from, to, Ballistica::STOP_TARGET);
	checkPath(b, {18, 19, 20, 21, 22},
	          "STOP_TARGET: path still runs past the target");
	checkCollision(b, to, "STOP_TARGET: collides at the target");
	checkEq(b.dist, 3, "STOP_TARGET: dist is the target index");
	check(b.path.size() > b.dist + 1, "STOP_TARGET: tiles after collision kept");

	// PROJECTILE includes STOP_TARGET; no char/wall is in the way.
	Ballistica p(from, to, Ballistica::PROJECTILE);
	checkCollision(p, to, "PROJECTILE: collides at the target");
}

void testVertical() {
	resetWorld();
	makeOpenLevel(8, 8);
	const int from = cell(3, 1, 8);
	const int to = cell(3, 5, 8);

	Ballistica b(from, to, Ballistica::STOP_TARGET);
	checkPath(b, {11, 19, 27, 35, 43, 51},
	          "vertical: dy >= dx branch steps by width");
	checkCollision(b, to, "vertical: collides at the target");
	checkEq(b.dist, 4, "vertical: dist");
}

void testDiagonal() {
	resetWorld();
	makeOpenLevel(8, 8);
	const int from = cell(1, 1, 8);
	const int to = cell(5, 4, 8);

	Ballistica b(from, to, Ballistica::WONT_STOP);
	checkPath(b, {9, 18, 27, 28, 37, 46},
	          "diagonal: exact Bresenham sequence");
	checkCollision(b, 46, "diagonal: fallback collision is the last cell");
	checkEq(b.dist, 5, "diagonal: dist");
	checkEq(b.path.indexOf(to), 4, "diagonal: target at index 4");
}

void testSolidTerrain() {
	resetWorld();
	spd::Ref<TestLevel> level = makeOpenLevel(8, 8);
	const int from = cell(2, 2, 8);
	const int to = cell(5, 2, 8);
	const int wall = cell(4, 2, 8);

	// Hard wall: collide with the PREVIOUS cell.
	setTerrain(*level, wall, Terrain::WALL);
	Ballistica w(from, to, Ballistica::MAGIC_BOLT);
	checkCollision(w, cell(3, 2, 8), "WALL: collides one cell before the wall");
	checkEq(w.dist, 1, "WALL: dist");

	// Locked door is solid, not passable, not avoid: same as a wall.
	setTerrain(*level, wall, Terrain::LOCKED_DOOR);
	Ballistica l(from, to, Ballistica::MAGIC_BOLT | Ballistica::IGNORE_SOFT_SOLID);
	checkCollision(l, cell(3, 2, 8),
	               "LOCKED_DOOR: ignores IGNORE_SOFT_SOLID (hard solid)");

	// Closed door is solid AND passable (soft solid): stops ON it...
	setTerrain(*level, wall, Terrain::DOOR);
	Ballistica d(from, to, Ballistica::MAGIC_BOLT);
	checkCollision(d, wall, "DOOR: collides at the door cell");
	checkEq(d.dist, 2, "DOOR: dist");

	// ...unless IGNORE_SOFT_SOLID is set, then it passes through.
	Ballistica di(from, to,
	              Ballistica::MAGIC_BOLT | Ballistica::IGNORE_SOFT_SOLID);
	checkCollision(di, 22, "DOOR + IGNORE_SOFT_SOLID: passes the door");
	checkEq(di.dist, 4, "DOOR + IGNORE_SOFT_SOLID: dist");

	// With STOP_TARGET the bolt still reaches the target past the door.
	Ballistica dit(from, to,
	               Ballistica::PROJECTILE | Ballistica::IGNORE_SOFT_SOLID);
	checkCollision(dit, to, "DOOR + IGNORE_SOFT_SOLID + STOP_TARGET: target");

	// A chasm is avoid (not passable) but NOT solid: the bolt flies over it
	// (the first rule skips avoid cells, the second needs solid).
	setTerrain(*level, wall, Terrain::CHASM);
	Ballistica chasm(from, to, Ballistica::MAGIC_BOLT);
	checkCollision(chasm, 22, "CHASM: not a collision");
}

void testChars() {
	resetWorld();
	makeOpenLevel(8, 8);
	const int from = cell(2, 2, 8);
	const int to = cell(5, 2, 8);
	const int ch = cell(4, 2, 8);

	addCharAt(ch);
	Ballistica magic(from, to, Ballistica::MAGIC_BOLT);
	checkCollision(magic, ch, "STOP_CHARS: collides on the char");
	checkEq(magic.dist, 2, "STOP_CHARS: dist");

	// No STOP_CHARS bit -> the char is transparent.
	Ballistica solidOnly(from, to, Ballistica::STOP_SOLID);
	checkCollision(solidOnly, 22, "no STOP_CHARS: passes the char");

	// A char on the source cell is never a collision (:119, :137).
	resetWorld();
	makeOpenLevel(8, 8);
	addCharAt(from);
	Ballistica atSource(from, to, Ballistica::MAGIC_BOLT);
	checkCollision(atSource, 22, "char at source: not a collision");

	// PROJECTILE stops at the char before the target.
	resetWorld();
	makeOpenLevel(8, 8);
	addCharAt(ch);
	Ballistica proj(from, to, Ballistica::PROJECTILE);
	checkCollision(proj, ch, "PROJECTILE: char wins over target");
}

void testOutsideMap() {
	resetWorld();
	makeOpenLevel(8, 8);
	// Cell 0 is on the border, so insideMap() is false before the first step.
	Ballistica b(0, cell(5, 2, 8), Ballistica::STOP_TARGET);
	checkPath(b, {0}, "outside map: path is just the source");
	checkCollision(b, 0, "outside map: collision is the source");
	checkEq(b.dist, 0, "outside map: dist 0");
}

void testSubPath() {
	resetWorld();
	makeOpenLevel(8, 8);
	Ballistica b(cell(2, 2, 8), cell(5, 2, 8), Ballistica::WONT_STOP);
	// path = [18, 19, 20, 21, 22]

	checkList(b.subPath(1, 3), {19, 20, 21}, "subPath(1,3) is inclusive");
	checkList(b.subPath(0, 99), {18, 19, 20, 21, 22},
	          "subPath clamps end to the last index");
	checkList(b.subPath(0, 0), {18}, "subPath(0,0) is one cell");
	checkList(b.subPath(-1, 2), {}, "subPath(-1,2) is empty");
	checkList(b.subPath(3, 1), {}, "subPath(3,1) is empty");
	checkList(b.subPath(0, -5), {}, "subPath(0,-5) is empty");
	checkList(b.subPath(6, 9), {}, "subPath(6,9) is empty");
}

}  // namespace

int main() {
	testConstants();
	testOpenTrajectory();
	testStopTarget();
	testVertical();
	testDiagonal();
	testSolidTerrain();
	testChars();
	testOutsideMap();
	testSubPath();
	resetWorld();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks failed\n", g_failures, g_checks);
		return EXIT_FAILURE;
	}
	std::printf("all %d checks passed\n", g_checks);
	return EXIT_SUCCESS;
}
