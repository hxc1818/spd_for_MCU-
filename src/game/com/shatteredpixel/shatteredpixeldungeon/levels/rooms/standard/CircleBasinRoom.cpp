// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleBasinRoom
// (SPN v4.0.3). See CircleBasinRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleBasinRoom.h"

#include <cstddef>
#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "CircleBasinRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// PatchRoom forwards StandardRoom's DeferSizeCat tag. See the header.
CircleBasinRoom::CircleBasinRoom() : PatchRoom(PatchRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return sizeCat.minDim+1; } (:32-34)
int CircleBasinRoom::minWidth() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CircleBasinRoom::minWidth(): sizeCat is null");
	}
	return sizeCat->minDim + 1;
}

// Java: @Override public int minHeight() { return sizeCat.minDim+1; } (:34-36)
int CircleBasinRoom::minHeight() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CircleBasinRoom::minHeight(): sizeCat is null");
	}
	return sizeCat->minDim + 1;
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 3, 1}; }
// (:39-42)
std::array<float, 3> CircleBasinRoom::sizeCatProbs() const {
	return {0.0f, 3.0f, 1.0f};
}

// Java: @Override public Rect resize(int w, int h) (:44-50) -- cannot roll even
// numbers. C++ SHADOW of Rect::resize; see the header.
Rect& CircleBasinRoom::resize(int w, int h) {
	Rect::resize(w, h);
	if (width() % 2 == 0) right--;
	if (height() % 2 == 0) bottom--;
	return *this;
}

// Java: @Override protected float fill() (:52-55)
float CircleBasinRoom::fill() const {
	return 0.5f;
}

// Java: @Override protected int clustering() (:57-60)
int CircleBasinRoom::clustering() const {
	return 5;
}

// Java: @Override protected boolean ensurePath() (:62-65)
bool CircleBasinRoom::ensurePath() const {
	return false;
}

// Java: @Override protected boolean cleanEdges() (:67-70)
bool CircleBasinRoom::cleanEdges() const {
	return false;
}

// Java: @Override public void paint(Level level) (:72-116)
void CircleBasinRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CircleBasinRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		if (entry.value->x == left || entry.value->x == right) {
			Painter::drawInside(level, *this, *entry.value, width() / 2,
			                    Terrain::EMPTY);
		} else {
			Painter::drawInside(level, *this, *entry.value, height() / 2,
			                    Terrain::EMPTY);
		}
	}

	Painter::fillEllipse(level, *this, 3, Terrain::CHASM);

	Point start(left + width() / 2, top + 3);
	Point end(left + width() / 2, bottom - 3);
	Painter::drawLine(level, start, end, Terrain::EMPTY_SP);

	start.set(left + 3, top + height() / 2);
	end.set(right - 3, top + height() / 2);
	Painter::drawLine(level, start, end, Terrain::EMPTY_SP);

	if (width() > 11 || height() > 11) {
		// Java names this local `center`, shadowing the center() method it
		// calls; renamed for the C++ no-shadowing rule.
		const Point c = this->center();
		Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::EMPTY_SP);
		Painter::set(level, c, Terrain::WALL);
	}

	setupPatch(level);

	// Java (:104-114): the water patch is clipped to floor tiles; a wall tile
	// directly above a newly flooded cell becomes WALL_DECO.
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			const int cell = i * level.width() + j;
			if (mapAt(level, cell) == Terrain::EMPTY &&
			    patch[static_cast<size_t>(xyToPatchCoords(j, i))]) {
				mapAt(level, cell) = Terrain::WATER;
				if (mapAt(level, cell - level.width()) == Terrain::WALL) {
					mapAt(level, cell - level.width()) = Terrain::WALL_DECO;
				}
			}
		}
	}
}

const char* CircleBasinRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredCircleBasinRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"CircleBasinRoom",
	CircleBasinRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
