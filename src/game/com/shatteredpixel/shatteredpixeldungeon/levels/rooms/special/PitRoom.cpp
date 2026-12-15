// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom
// (SPN v4.0.3). See PitRoom.h for what is ported and what is still a TODO.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PitRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Heap;
using items::Item;

namespace {

// Java: Challenges.isItemBlocked(mainLoot) tests `item instanceof Dewdrop`;
// Dewdrop is not ported, so no item can match today (false is Java's answer
// for every other item). Once Dewdrop lands its isInstanceOf chain makes this
// exact.
bool itemBlocked(const spd::Ref<Item>& item) {
	return Challenges::isItemBlocked(item->isInstanceOf(
		"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop"));
}

// Java: level.drop(...) returns a non-null Heap; the port's Level::drop() is a
// loud stub, and a null result would be Java's NullPointerException.
// TODO(Level::drop): not implemented at this commit (Item/Heap placement) --
// every drop below aborts after the RNG draws Java makes before it.
spd::Ref<Heap> dropOrThrow(Level& level, spd::Ref<Item> item, int cell,
                          const char* where) {
	spd::Ref<Heap> heap = level.drop(item, cell);
	if (heap == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Level::drop returned null", where);
	}
	return heap;
}

// Java: private static Item prize( Level level ) (:97-104). The level is not
// read by Java either; kept for the signature.
spd::Ref<Item> prize(Level& level) {
	(void)level;
	const Generator::Category categories[] = {
		Generator::Category::POTION, Generator::Category::SCROLL,
		Generator::Category::FOOD, Generator::Category::GOLD};
	return Generator::random(Random::oneOf(categories, 4));
}

}  // namespace

// Java: @Override public int minWidth() { return 6; } (:39) -- increase min
// size slightly to prevent tiny 3x3 wraith fights.
int PitRoom::minWidth() const {
	return 6;
}

// Java: public int minHeight() { return 6; } (:40)
int PitRoom::minHeight() const {
	return 6;
}

// Java: @Override public int maxWidth() { return 9; } (:43) -- reduce max size
// to ensure the well is visible in normal circumstances.
int PitRoom::maxWidth() const {
	return 9;
}

// Java: public int maxHeight() { return 9; } (:44)
int PitRoom::maxHeight() const {
	return 9;
}

// Java: public void paint( Level level ) (:46-95)
void PitRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java: entrance.set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "PitRoom::paint(): no entrance Door");
	}
	entranceDoor->set(Door::Type::CRYSTAL);

	// Java: Point well = null; ... (Java's null is the false flag). Point has
	// a user-declared copy constructor but no copy assignment in the port
	// (-Wdeprecated-copy), so each branch writes through set() exactly as
	// Java's constructor arguments are evaluated (x first, then the one draw).
	Point well;
	bool hasWell = false;
	if (entranceDoor->x == left) {
		const int wellY = Random::Int(2) == 0 ? top + 1 : bottom - 1;
		well.set(right - 1, wellY);
		hasWell = true;
	} else if (entranceDoor->x == right) {
		const int wellY = Random::Int(2) == 0 ? top + 1 : bottom - 1;
		well.set(left + 1, wellY);
		hasWell = true;
	} else if (entranceDoor->y == top) {
		const int wellX = Random::Int(2) == 0 ? left + 1 : right - 1;
		well.set(wellX, bottom - 1);
		hasWell = true;
	} else if (entranceDoor->y == bottom) {
		const int wellX = Random::Int(2) == 0 ? left + 1 : right - 1;
		well.set(wellX, top + 1);
		hasWell = true;
	}
	if (!hasWell) {
		// Java: Painter.set(level, null, ...) -- an entrance is always on an
		// edge, so this is only the faithful NPE for a malformed Door.
		spd::throwJavaException("NullPointerException",
		                        "PitRoom::paint(): entrance is not on an edge");
	}
	Painter::set(level, well, Terrain::EMPTY_WELL);

	int remains = level.pointToCell(center());

	// Java: Item mainLoot = null;
	spd::Ref<Item> mainLoot;
	do {
		switch (Random::Int(3)) {
		case 0:
			mainLoot = Generator::random(Generator::Category::RING);
			break;
		case 1:
			mainLoot = Generator::random(Generator::Category::ARTIFACT);
			break;
		case 2: {
			const Generator::Category categories[] = {
				Generator::Category::WEAPON, Generator::Category::WEAPON,
				Generator::Category::MISSILE, Generator::Category::ARMOR,
				Generator::Category::ARMOR};
			mainLoot = Generator::random(Random::oneOf(categories, 5));
			break;
		}
		default:
			break;
		}
	} while (mainLoot == nullptr || itemBlocked(mainLoot));

	// Java: level.drop(mainLoot, remains).setHauntedIfCursed().type =
	//       Heap.Type.SKELETON;
	dropOrThrow(level, mainLoot, remains, "PitRoom::paint")
		->setHauntedIfCursed()
		.type = Heap::Type::SKELETON;

	int n = Random::IntRange(1, 2);
	for (int i = 0; i < n; i++) {
		dropOrThrow(level, prize(level), remains, "PitRoom::paint")
			->setHauntedIfCursed();
	}

	// Java: level.drop( new CrystalKey( Dungeon.depth ), remains );
	(void)dropOrThrow(level,
	                  spd::makeRef<items::keys::CrystalKey>(Dungeon::depth),
	                  remains, "PitRoom::paint");
}

// Java: @Override public boolean canPlaceTrap(Point p) (:106-111) -- the
// player is already weak after landing and will likely need to kite the ghost.
bool PitRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:113-116) -- keep the
// well visible through the door.
bool PitRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

const char* PitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool PitRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom",
	PitRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
