// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatueLineRoom
// (SPN v4.0.3). See StatueLineRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatueLineRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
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
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(5, super.minWidth()); }
// (:34-36)
int StatueLineRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:38-40)
int StatueLineRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public void paint(Level level) (:49-86)
void StatueLineRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	std::array<float, 4> sidePreferences = {1.0f, 1.0f, 1.0f, 1.0f};

	// try to place the deco objects along a wall without doors
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StatueLineRoom::paint(): connected room has no Door yet");
		}
		Door& door = *entry.value;
		door.set(Door::Type::REGULAR);
		if (door.y == top) sidePreferences[N] -= 2;
		if (door.y == top + 1) sidePreferences[N] -= 1;

		if (door.y == bottom) sidePreferences[S] -= 2;
		if (door.y == bottom - 1) sidePreferences[S] -= 1;

		if (door.x == left) sidePreferences[W] -= 2;
		if (door.x == left + 1) sidePreferences[W] -= 1;

		if (door.x == right) sidePreferences[E] -= 2;
		if (door.x == right - 1) sidePreferences[E] -= 1;
	}

	// if there are no walls with no doors, prefer fewer doors (corner doors
	// count for half)
	int chosenSide = Random::chances(sidePreferences.data(), 4);
	while (chosenSide == -1) {
		sidePreferences[N]++;
		sidePreferences[E]++;
		sidePreferences[S]++;
		sidePreferences[W]++;
		chosenSide = Random::chances(sidePreferences.data(), 4);
	}

	fillAlongSide(chosenSide, level);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StatueLineRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 1, Terrain::EMPTY);
	}
}

// Java: protected int decoTerrain() (:88-90)
int StatueLineRoom::decoTerrain() {
	return Terrain::STATUE;
}

// Java: private void fillAlongSide(Integer side, Level level) (:92-107)
void StatueLineRoom::fillAlongSide(int side, Level& level) {
	switch (side) {
	case N:
		Painter::drawLine(level, Point(left + 1, top + 1),
		                  Point(right - 1, top + 1), decoTerrain());
		break;
	case E:
		Painter::drawLine(level, Point(right - 1, top + 1),
		                  Point(right - 1, bottom - 1), decoTerrain());
		break;
	case S:
		Painter::drawLine(level, Point(left + 1, bottom - 1),
		                  Point(right - 1, bottom - 1), decoTerrain());
		break;
	case W:
		Painter::drawLine(level, Point(left + 1, top + 1),
		                  Point(left + 1, bottom - 1), decoTerrain());
		break;
	default:
		// Java's switch has no default; chosenSide is always one of 0..3.
		break;
	}
}

const char* StatueLineRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredStatueLineRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"StatueLineRoom",
	StatueLineRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
