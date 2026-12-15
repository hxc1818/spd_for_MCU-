// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RuinsRoom
// (SPN v4.0.3). See RuinsRoom.h (including the PatchRoom superclass note).
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RuinsRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RuinsRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
RuinsRoom::RuinsRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 2, 1}; }
// (:33-36)
std::array<float, 3> RuinsRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) { return true; }
// (:38-41)
bool RuinsRoom::canMerge(Level& l, Room& other,
                         const spd::game::com::watabou::utils::Point& p,
                         int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return true;
}

// Java: @Override protected float fill() (:43-51)
// fill scales from ~30% at 4x4, to ~60% at 18x18
float RuinsRoom::fill() const {
	const int scale = spd::Math::min(width() * height(), 18 * 18);
	return 0.30f + static_cast<float>(scale) / 1024.0f;
}

// Java: @Override protected int clustering() { return 0; } (:53-56)
int RuinsRoom::clustering() const {
	return 0;
}

// Java: @Override protected boolean ensurePath() { return connected.size() > 0; }
// (:58-61)
bool RuinsRoom::ensurePath() const {
	return connected.size() > 0;
}

// Java: @Override protected boolean cleanEdges() { return true; } (:63-66)
bool RuinsRoom::cleanEdges() const {
	return true;
}

// Java PatchRoom.xyToPatchCoords (:136-138)
int RuinsRoom::xyToPatchCoords(int x, int y) const {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

// Java indexes patch[] unchecked; C++ vector[] would be UB.
bool RuinsRoom::patchAt(int index) const {
	if (index < 0 || static_cast<size_t>(index) >= patch_.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RuinsRoom: patch index %d, patch %d", index,
		                        static_cast<int>(patch_.size()));
	}
	return patch_[static_cast<size_t>(index)] != 0;
}

void RuinsRoom::setPatch(int index, bool value) {
	if (index < 0 || static_cast<size_t>(index) >= patch_.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RuinsRoom: patch index %d, patch %d", index,
		                        static_cast<int>(patch_.size()));
	}
	patch_[static_cast<size_t>(index)] = value ? 1 : 0;
}

// Java PatchRoom.cleanDiagonalEdges (:108-134) -- removes all diagonal-only
// adjacent filled patch areas, handy for making things look cleaner.
void RuinsRoom::cleanDiagonalEdges() {
	if (patch_.empty()) return;

	const int pWidth = width() - 2;
	if (pWidth <= 0) {
		// Java: `i % pWidth` throws ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "RuinsRoom::cleanDiagonalEdges(): width %d",
		                        width());
	}

	for (int i = 0; i < static_cast<int>(patch_.size()) - pWidth; i++) {
		if (!patchAt(i)) continue;

		// we don't need to check above because we are either at the top
		// or have already dealt with those tiles

		// down-left
		if (i % pWidth != 0) {
			if (patchAt(i - 1 + pWidth) &&
			    !(patchAt(i - 1) || patchAt(i + pWidth))) {
				setPatch(i - 1 + pWidth, false);
			}
		}

		// down-right
		if ((i + 1) % pWidth != 0) {
			if (patchAt(i + 1 + pWidth) &&
			    !(patchAt(i + 1) || patchAt(i + pWidth))) {
				setPatch(i + 1 + pWidth, false);
			}
		}
	}
}

// Java PatchRoom.setupPatch (:40-92)
void RuinsRoom::setupPatch(Level& level) {
	int attempts = 0;
	if (ensurePath()) {
		// Java: float fill = fill(); -- the local cannot share the method's
		// name in C++, so it is fillRate here.
		float fillRate = fill();
		PathFinder::setMapSize(width() - 2, height() - 2);
		bool valid;
		do {
			patch_ = Patch::generate(width() - 2, height() - 2, fillRate,
			                         clustering(), true);
			int startPoint = level.pointToCell(center());
			for (const auto& entry : connected.entries()) {
				if (entry.value == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"RuinsRoom::setupPatch(): connected room has no Door "
						"yet");
				}
				const Door& door = *entry.value;
				if (door.x == left) {
					startPoint = xyToPatchCoords(door.x + 1, door.y);
					setPatch(xyToPatchCoords(door.x + 1, door.y), false);
					setPatch(xyToPatchCoords(door.x + 2, door.y), false);
				} else if (door.x == right) {
					startPoint = xyToPatchCoords(door.x - 1, door.y);
					setPatch(xyToPatchCoords(door.x - 1, door.y), false);
					setPatch(xyToPatchCoords(door.x - 2, door.y), false);
				} else if (door.y == top) {
					startPoint = xyToPatchCoords(door.x, door.y + 1);
					setPatch(xyToPatchCoords(door.x, door.y + 1), false);
					setPatch(xyToPatchCoords(door.x, door.y + 2), false);
				} else if (door.y == bottom) {
					startPoint = xyToPatchCoords(door.x, door.y - 1);
					setPatch(xyToPatchCoords(door.x, door.y - 1), false);
					setPatch(xyToPatchCoords(door.x, door.y - 2), false);
				}
			}

			PathFinder::buildDistanceMap(startPoint, BArray::not_(patch_));

			valid = true;
			for (int i = 0; i < static_cast<int>(patch_.size()); i++) {
				if (static_cast<size_t>(i) >= PathFinder::distance.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"RuinsRoom::setupPatch(): distance %d, map %d", i,
						static_cast<int>(PathFinder::distance.size()));
				}
				if (!patchAt(i) && PathFinder::distance[static_cast<size_t>(i)] ==
				                       spd::Integer::MAX_VALUE) {
					valid = false;
					break;
				}
			}
			attempts++;
			if (attempts > 100) {
				fillRate -= 0.01f;
				attempts = 0;
			}
		} while (!valid);
		PathFinder::setMapSize(level.width(), level.height());
	} else {
		patch_ = Patch::generate(width() - 2, height() - 2, fill(),
		                         clustering(), true);
	}
	if (cleanEdges()) {
		cleanDiagonalEdges();
	}
}

// Java: @Override public void paint(Level level) (:68-99)
void RuinsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RuinsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			if (patchAt(xyToPatchCoords(j, i))) {

				// isolated bits of wall are turned into rubble
				bool wall;
				if (i > top + 1 && i < bottom - 1 && j > left + 1 &&
				    j < right - 1) {
					int adjacent = 0;
					if (patchAt(xyToPatchCoords(j - 1, i))) adjacent++;
					if (patchAt(xyToPatchCoords(j + 1, i))) adjacent++;
					if (patchAt(xyToPatchCoords(j, i - 1))) adjacent++;
					if (patchAt(xyToPatchCoords(j, i + 1))) adjacent++;
					wall = Random::Int(2) < adjacent;
				} else {
					wall = true;
				}

				const int cell = i * level.width() + j;
				mapAt(level, cell) =
					wall ? Terrain::WALL : Terrain::REGION_DECO;
			}
		}
	}
}

const char* RuinsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredRuinsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RuinsRoom",
	RuinsRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
