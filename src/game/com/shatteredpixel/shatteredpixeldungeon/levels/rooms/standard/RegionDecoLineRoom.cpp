// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoLineRoom
// (SPN v4.0.3). See RegionDecoLineRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoLineRoom.h"

#include <cstring>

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

namespace {

// Java: private static final Integer N = 0, E = 1, S = 2, W = 3;
// (StatueLineRoom.java:43-46)
constexpr int N = 0;
constexpr int E = 1;
constexpr int S = 2;
constexpr int W = 3;

// Java: other instanceof StatueLineRoom. StatueLineRoom is not ported at this
// commit; the name is kept so the chain is right once it lands.
const char* const kStatueLineRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"StatueLineRoom";

}  // namespace

// Java: @Override public int minWidth() { return Math.max(5, super.minWidth()); }
// (StatueLineRoom.java:33-35)
int RegionDecoLineRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (StatueLineRoom.java:37-40)
int RegionDecoLineRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public void paint(Level level) (StatueLineRoom.java:48-86)
void RegionDecoLineRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	float sidePreferences[4] = {1, 1, 1, 1};

	// try to place the deco objects along a wall without doors
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RegionDecoLineRoom::paint(): connected room has no Door yet");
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
	int chosenSide = Random::chances(sidePreferences, 4);
	while (chosenSide == -1) {
		sidePreferences[N]++;
		sidePreferences[E]++;
		sidePreferences[S]++;
		sidePreferences[W]++;
		chosenSide = Random::chances(sidePreferences, 4);
	}

	fillAlongSide(chosenSide, level);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RegionDecoLineRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 1, Terrain::EMPTY);
	}
}

// Java: protected int decoTerrain() { return Terrain.REGION_DECO; }
// (RegionDecoLineRoom.java:28-31)
int RegionDecoLineRoom::decoTerrain() {
	return Terrain::REGION_DECO;
}

// Java: private void fillAlongSide(Integer side, Level level)
// (StatueLineRoom.java:92-107)
void RegionDecoLineRoom::fillAlongSide(int side, Level& level) {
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
		break;  // Java's switch has no default; chances() only returns 0..3.
	}
}

// -fno-rtti type test (Room.h): this class, the unported StatueLineRoom base
// it has in Java, and StandardRoom/Room.
bool RegionDecoLineRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       std::strcmp(javaClassName, kStatueLineRoomName) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* RegionDecoLineRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"RegionDecoLineRoom",
	RegionDecoLineRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
