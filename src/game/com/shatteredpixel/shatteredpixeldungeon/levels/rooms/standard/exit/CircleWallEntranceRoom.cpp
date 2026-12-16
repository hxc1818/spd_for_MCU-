// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleWallEntranceRoom (SPN v4.0.3). See CircleWallEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleWallEntranceRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"CircleWallEntranceRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. CircleWallRoom's C++ constructor already made that single
// draw with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
CircleWallEntranceRoom::CircleWallEntranceRoom() : CircleWallRoom(CircleWallRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 11); }
// (:36-39)
int CircleWallEntranceRoom::minWidth() const {
	return spd::Math::max(CircleWallRoom::minWidth(), 11);
}

// Java: @Override public int minHeight() (:41-43)
int CircleWallEntranceRoom::minHeight() const {
	return spd::Math::max(CircleWallRoom::minHeight(), 11);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:46-48)
std::array<float, 3> CircleWallEntranceRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; } (:51-53)
bool CircleWallEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level) (:56-85)
void CircleWallEntranceRoom::paint(Level& level) {
	CircleWallRoom::paint(level);

	Point p = center();

	const int cell = level.pointToCell(p);
	for (int i : PathFinder::NEIGHBOURS8) {
		if (mapAt(level, cell + 2 * i) == Terrain::WALL) {
			Painter::set(level, cell + i, Terrain::EMPTY);
		}
	}
	Painter::set(level, p, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, level.pointToCell(p),
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	int xDir = 0, yDir = 0;
	if (Random::Int(2) == 0) {
		xDir = Random::Int(2) == 0 ? 1 : -1;
	} else {
		yDir = Random::Int(2) == 0 ? 1 : -1;
	}

	p.x += 2 * xDir;
	p.y += 2 * yDir;

	while (mapAt(level, level.pointToCell(p)) == Terrain::WALL) {
		Painter::set(level, p, Terrain::EMPTY);
		p.x += xDir;
		p.y += yDir;
	}
}

const char* CircleWallEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCircleWallEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"CircleWallEntranceRoom",
	CircleWallEntranceRoom);

}  // namespace

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
