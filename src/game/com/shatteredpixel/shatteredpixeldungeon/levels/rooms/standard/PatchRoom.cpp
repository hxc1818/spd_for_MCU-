// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PatchRoom
// (SPN v4.0.3). See PatchRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"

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

namespace {

// Java indexes boolean[] unchecked; a bad index is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
uint8_t& patchAt(BoolArray& patch, int index) {
	if (index < 0 || static_cast<size_t>(index) >= patch.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "PatchRoom: patch index %d, length %d", index,
		                        static_cast<int>(patch.size()));
	}
	return patch[static_cast<size_t>(index)];
}

}  // namespace

// Java: protected void setupPatch(Level level) (:40-92)
void PatchRoom::setupPatch(Level& level) {
	int attempts = 0;
	if (ensurePath()) {
		// Java's local `float fill` shadows the fill() method; renamed (see the
		// header).
		float fillRate = fill();
		PathFinder::setMapSize(width() - 2, height() - 2);
		bool valid;
		do {
			patch = Patch::generate(width() - 2, height() - 2, fillRate,
			                        clustering(), true);
			int startPoint = level.pointToCell(center());
			for (const auto& entry : connected.entries()) {
				if (entry.value == nullptr) {
					// Java dereferences the null Door here.
					spd::throwJavaException(
						"NullPointerException",
						"PatchRoom::setupPatch(): connected room has no Door "
						"yet");
				}
				const Door& door = *entry.value;
				if (door.x == left) {
					startPoint = xyToPatchCoords(door.x + 1, door.y);
					patchAt(patch, xyToPatchCoords(door.x + 1, door.y)) = false;
					patchAt(patch, xyToPatchCoords(door.x + 2, door.y)) = false;
				} else if (door.x == right) {
					startPoint = xyToPatchCoords(door.x - 1, door.y);
					patchAt(patch, xyToPatchCoords(door.x - 1, door.y)) = false;
					patchAt(patch, xyToPatchCoords(door.x - 2, door.y)) = false;
				} else if (door.y == top) {
					startPoint = xyToPatchCoords(door.x, door.y + 1);
					patchAt(patch, xyToPatchCoords(door.x, door.y + 1)) = false;
					patchAt(patch, xyToPatchCoords(door.x, door.y + 2)) = false;
				} else if (door.y == bottom) {
					startPoint = xyToPatchCoords(door.x, door.y - 1);
					patchAt(patch, xyToPatchCoords(door.x, door.y - 1)) = false;
					patchAt(patch, xyToPatchCoords(door.x, door.y - 2)) = false;
				}
			}

			PathFinder::buildDistanceMap(startPoint, BArray::not_(patch, nullptr));

			valid = true;
			for (size_t i = 0; i < patch.size(); i++) {
				if (!patch[i] && PathFinder::distance[i] == Integer::MAX_VALUE) {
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
		patch = Patch::generate(width() - 2, height() - 2, fill(), clustering(),
		                        true);
	}
	if (cleanEdges()) {
		cleanDiagonalEdges();
	}
}

// convenience method for the common case of just setting all terrain in the
// patch to a value
//
// Java: protected void fillPatch(Level level, int terrain) (:94-104)
void PatchRoom::fillPatch(Level& level, int terrain) {
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			if (patch[static_cast<size_t>(xyToPatchCoords(j, i))]) {
				int cell = i * level.width() + j;
				if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"PatchRoom::fillPatch(): map index %d, map %d", cell,
						static_cast<int>(level.map.size()));
				}
				level.map[static_cast<size_t>(cell)] = terrain;
			}
		}
	}
}

// removes all diagonal-only adjacent filled patch areas, handy for making
// things look cleaner
// note that this will reduce the fill rate very slightly
//
// Java: protected void cleanDiagonalEdges() (:106-134)
void PatchRoom::cleanDiagonalEdges() {
	if (patch.empty()) return;  // Java: patch == null

	int pWidth = width() - 2;

	for (int i = 0; i < static_cast<int>(patch.size()) - pWidth; i++) {
		if (!patch[static_cast<size_t>(i)]) continue;

		// we don't need to check above because we are either at the top
		// or have already dealt with those tiles

		// down-left
		if (i % pWidth != 0) {
			if (patch[static_cast<size_t>(i - 1 + pWidth)] &&
			    !(patch[static_cast<size_t>(i - 1)] ||
			      patch[static_cast<size_t>(i + pWidth)])) {
				patch[static_cast<size_t>(i - 1 + pWidth)] = false;
			}
		}

		// down-right
		if ((i + 1) % pWidth != 0) {
			if (patch[static_cast<size_t>(i + 1 + pWidth)] &&
			    !(patch[static_cast<size_t>(i + 1)] ||
			      patch[static_cast<size_t>(i + pWidth)])) {
				patch[static_cast<size_t>(i + 1 + pWidth)] = false;
			}
		}
	}
}

// Java: protected int xyToPatchCoords(int x, int y) (:136-138)
int PatchRoom::xyToPatchCoords(int x, int y) {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

const char* PatchRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
