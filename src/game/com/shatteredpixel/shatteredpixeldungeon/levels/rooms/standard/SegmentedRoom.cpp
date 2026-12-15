// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SegmentedRoom
// (SPN v4.0.3). See SegmentedRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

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
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SegmentedRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
SegmentedRoom::SegmentedRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:34-36)
int SegmentedRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:39-41)
int SegmentedRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{9, 3, 1}; }
// (:44-46)
std::array<float, 3> SegmentedRoom::sizeCatProbs() const {
	return {9.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:49-60)
void SegmentedRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SegmentedRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		// set door areas to be empty to help with create walls logic
		Painter::set(level, *entry.value, Terrain::EMPTY);
	}

	createWalls(level, Rect(left + 1, top + 1, right - 1, bottom - 1));
}

// Java: private void createWalls(Level level, Rect area) (:62-115)
void SegmentedRoom::createWalls(Level& level, const Rect& area) {
	if (spd::Math::max(area.width() + 1, area.height() + 1) < 5 ||
	    spd::Math::min(area.width() + 1, area.height() + 1) < 3) {
		return;
	}

	int tries = 10;

	// splitting top/bottom
	if (area.width() > area.height() ||
	    (area.width() == area.height() && Random::Int(2) == 0)) {

		do {
			const int splitX = Random::IntRange(area.left + 2, area.right - 2);

			if (mapAt(level, splitX + level.width() * (area.top - 1)) ==
			        Terrain::WALL &&
			    mapAt(level, splitX + level.width() * (area.bottom + 1)) ==
			        Terrain::WALL) {
				tries = 0;

				Painter::drawLine(level, Point(splitX, area.top),
				                  Point(splitX, area.bottom), Terrain::WALL);

				const int spaceTop =
					Random::IntRange(area.top, area.bottom - 1);
				Painter::set(level, splitX, spaceTop, Terrain::EMPTY);
				Painter::set(level, splitX, spaceTop + 1, Terrain::EMPTY);

				createWalls(level, Rect(area.left, area.top, splitX - 1,
				                       area.bottom));
				createWalls(level, Rect(splitX + 1, area.top, area.right,
				                       area.bottom));
			}

		} while (--tries > 0);

		// splitting left/right
	} else {

		do {
			const int splitY = Random::IntRange(area.top + 2, area.bottom - 2);

			if (mapAt(level, area.left - 1 + level.width() * splitY) ==
			        Terrain::WALL &&
			    mapAt(level, area.right + 1 + level.width() * splitY) ==
			        Terrain::WALL) {
				tries = 0;

				Painter::drawLine(level, Point(area.left, splitY),
				                  Point(area.right, splitY), Terrain::WALL);

				const int spaceLeft =
					Random::IntRange(area.left, area.right - 1);
				Painter::set(level, spaceLeft, splitY, Terrain::EMPTY);
				Painter::set(level, spaceLeft + 1, splitY, Terrain::EMPTY);

				createWalls(level,
				            Rect(area.left, area.top, area.right, splitY - 1));
				createWalls(level,
				            Rect(area.left, splitY + 1, area.right, area.bottom));
			}

		} while (--tries > 0);
	}
}

const char* SegmentedRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredSegmentedRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SegmentedRoom",
	SegmentedRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
