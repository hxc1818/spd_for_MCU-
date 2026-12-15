// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.DiamondGooRoom
// (SPN v4.0.3). See DiamondGooRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/DiamondGooRoom.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

// Java int[] access: an out-of-range index is ArrayIndexOutOfBoundsException,
// never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "DiamondGooRoom: map cell %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: public void paint(Level level) (:42-75)
void DiamondGooRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillDiamond(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		const spd::Ref<Door>& door = entry.value;
		if (door == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"DiamondGooRoom::paint(): connected room has no Door yet");
		}
		door->set(Door::Type::REGULAR);
		Point dir;
		if (door->x == left) {
			dir = Point(1, 0);
		} else if (door->y == top) {
			dir = Point(0, 1);
		} else if (door->x == right) {
			dir = Point(-1, 0);
		} else {
			dir = Point(0, -1);
		}

		Point curr(*door);
		do {
			Painter::set(level, curr, Terrain::EMPTY_SP);
			curr.x += dir.x;
			curr.y += dir.y;
		} while (mapAt(level, level.pointToCell(curr)) == Terrain::WALL);
	}

	Painter::fill(level, left + width() / 2 - 1, top + height() / 2 - 2,
	              2 + width() % 2, 4 + height() % 2, Terrain::WATER);
	Painter::fill(level, left + width() / 2 - 2, top + height() / 2 - 1,
	              4 + width() % 2, 2 + height() % 2, Terrain::WATER);

	setupGooNest(level);

	spd::Ref<actors::mobs::Goo> boss = spd::makeRef<actors::mobs::Goo>();
	boss->pos = level.pointToCell(center());
	level.mobs.add(boss);
}

// Java: @Override public boolean canPlaceWater(Point p) (:77-80)
bool DiamondGooRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

const char* DiamondGooRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "DiamondGooRoom";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"DiamondGooRoom",
	DiamondGooRoom);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
