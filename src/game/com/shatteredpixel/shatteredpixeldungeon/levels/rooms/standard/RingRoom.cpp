// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RingRoom
// (SPN v4.0.3). See RingRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RingRoom.h"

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

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
RingRoom::RingRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:32-35)
int RingRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:37-40)
int RingRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{9, 3, 1}; }
// (:42-45)
std::array<float, 3> RingRoom::sizeCatProbs() const {
	return {9.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:47-96)
void RingRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	int minDim = spd::Math::min(width(), height());
	// Java: (int)Math.floor(0.2f*(minDim+3)) -- a float product widened to
	// double for Math.floor(double).
	int passageWidth = spd::Math::toInt(spd::Math::floor(
		static_cast<double>(0.2f * static_cast<float>(minDim + 3))));
	Painter::fill(level, *this, passageWidth + 1, Terrain::WALL);

	if (minDim >= 10) {
		Painter::fill(level, *this, passageWidth + 2, centerDecoTiles());
		Point center = this->center();
		int xDir = 0;
		int yDir = 0;

		// prefer to make the door further away if possible
		if (Random::Int(2) == 0) {
			if (center.x < (left + right) / 2.0f) {
				xDir = 1;
			} else if (center.x > (left + right) / 2.0f) {
				xDir = -1;
			} else {
				xDir = Random::Int(2) == 0 ? 1 : -1;
			}
		} else {
			if (center.y < (top + bottom) / 2.0f) {
				yDir = 1;
			} else if (center.y > (top + bottom) / 2.0f) {
				yDir = -1;
			} else {
				yDir = Random::Int(2) == 0 ? 1 : -1;
			}
		}

		Painter::set(level, center, Terrain::EMPTY_SP);
		placeCenterDetail(level, level.pointToCell(center));

		center.x += xDir;
		center.y += yDir;
		// Java indexes level.map unchecked and throws
		// ArrayIndexOutOfBoundsException at the border; do the same.
		while (true) {
			const int cell = level.pointToCell(center);
			if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"RingRoom::paint(): centre walk left the map at %d", cell);
			}
			if (level.map[static_cast<size_t>(cell)] == Terrain::WALL) {
				break;
			}
			Painter::set(level, center, Terrain::EMPTY_SP);
			center.x += xDir;
			center.y += yDir;
		}
		Painter::set(level, center, Terrain::DOOR);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RingRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

// Java: protected int centerDecoTiles() { return Terrain.REGION_DECO_ALT; }
// (:98-100)
int RingRoom::centerDecoTiles() {
	return Terrain::REGION_DECO_ALT;
}

// Java: protected void placeCenterDetail(Level level, int pos)
//   { level.drop(level.findPrizeItem(), pos); } (:102-104)
//
// Level::drop is a loud stub at this commit; calling it keeps Java's control
// flow and aborts with the stub's message rather than silently skipping the
// prize (see the header).
void RingRoom::placeCenterDetail(Level& level, int pos) {
	level.drop(level.findPrizeItem(), pos);
}

const char* RingRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RingRoom",
	RingRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
