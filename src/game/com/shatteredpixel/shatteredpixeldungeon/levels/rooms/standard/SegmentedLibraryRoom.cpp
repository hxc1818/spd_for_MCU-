// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// SegmentedLibraryRoom (SPN v4.0.3). See SegmentedLibraryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedLibraryRoom.h"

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
		                        "SegmentedLibraryRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
SegmentedLibraryRoom::SegmentedLibraryRoom()
	: StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 3, 1}; }
// (:36-38)
std::array<float, 3> SegmentedLibraryRoom::sizeCatProbs() const {
	return {0.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:41-75)
void SegmentedLibraryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::BOOKSHELF);
	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SegmentedLibraryRoom::paint(): connected room has no Door "
				"yet");
		}
		entry.value->set(Door::Type::REGULAR);
		// set door areas to be empty to help with create walls logic
		Painter::drawInside(level, *this, *entry.value, 2, Terrain::EMPTY_SP);
	}

	createWalls(level, Rect(left + 2, top + 2, right - 2, bottom - 2));

	for (int x = left + 1; x < right - 2; x++) {
		for (int y = top + 1; y < bottom - 2; y++) {
			const int cell = x + y * level.width();
			if (mapAt(level, cell) == Terrain::EMPTY_SP &&
			    (mapAt(level, cell - 1) == Terrain::BOOKSHELF ||
			     mapAt(level, cell - 1 + level.width()) == Terrain::BOOKSHELF)) {
				// Java names these width/height, shadowing the Room methods;
				// renamed (the project bans shadowing).
				int tileW = 1;
				int tileH = 1;
				while (mapAt(level, cell + tileW) == Terrain::EMPTY_SP &&
				       mapAt(level, cell + tileW + level.width()) ==
				           Terrain::EMPTY_SP) {
					tileW++;
				}
				while (mapAt(level, cell + (tileH * level.width())) ==
				           Terrain::EMPTY_SP &&
				       mapAt(level, cell + (tileH * level.width()) + 1) ==
				           Terrain::EMPTY_SP) {
					tileH++;
				}
				if (tileW > 1 && tileH > 1) {
					// Java: Carpet carpet = new Carpet();
					// carpet.setRect(x, y, width, height);
					// (the add is commented out in Java too). Carpet is
					// unported: nothing visual to do, but the scan still
					// skips the covered rows exactly like Java.
					y += tileH - 1;
				}
			}
		}
	}
}

// Java: private void createWalls(Level level, Rect area) (:77-135)
void SegmentedLibraryRoom::createWalls(Level& level, const Rect& area) {
	if (spd::Math::max(area.width() + 1, area.height() + 1) >= 4 &&
	    spd::Math::min(area.width() + 1, area.height() + 1) >= 3) {
		int tries = 10;

		// splitting top/bottom
		if (area.width() > area.height() ||
		    (area.width() == area.height() && Random::Int(2) == 0)) {

			do {
				const int splitX =
					Random::IntRange(area.left + 2, area.right - 2);

				if (mapAt(level,
				          splitX + level.width() * (area.top - 1)) ==
				        Terrain::BOOKSHELF &&
				    mapAt(level,
				          splitX + level.width() * (area.bottom + 1)) ==
				        Terrain::BOOKSHELF) {

					Painter::drawLine(level, Point(splitX, area.top),
					                  Point(splitX, area.bottom),
					                  Terrain::BOOKSHELF);

					const int spaceTop =
						Random::IntRange(area.top, area.bottom - 1);
					Painter::set(level, splitX, spaceTop, Terrain::EMPTY_SP);

					createWalls(level, Rect(area.left, area.top, splitX - 1,
					                       area.bottom));
					createWalls(level, Rect(splitX + 1, area.top,
					                       area.right, area.bottom));
					return;
				}

			} while (--tries > 0);

			// splitting left/right
		} else {

			do {
				const int splitY =
					Random::IntRange(area.top + 2, area.bottom - 2);

				if (mapAt(level,
				          area.left - 1 + level.width() * splitY) ==
				        Terrain::BOOKSHELF &&
				    mapAt(level,
				          area.right + 1 + level.width() * splitY) ==
				        Terrain::BOOKSHELF) {

					Painter::drawLine(level, Point(area.left, splitY),
					                  Point(area.right, splitY),
					                  Terrain::BOOKSHELF);

					const int spaceLeft =
						Random::IntRange(area.left, area.right - 1);
					Painter::set(level, spaceLeft, splitY, Terrain::EMPTY_SP);

					createWalls(level,
					            Rect(area.left, area.top, area.right,
					                 splitY - 1));
					createWalls(level,
					            Rect(area.left, splitY + 1, area.right,
					                 area.bottom));
					return;
				}

			} while (--tries > 0);
		}
	}

	// try to place a carpet if we didn't segment this area for any reason
	if (area.width() + 1 >= 2 && area.height() + 1 >= 2) {
		// Java: Carpet carpet = new Carpet();
		// carpet.setRect(area.left, area.top, area.width()+1, area.height()+1);
		// level.customTiles.add(carpet);
		// Carpet is unported at this commit: the custom-tile list stays empty.
	}
}

const char* SegmentedLibraryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredSegmentedLibraryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"SegmentedLibraryRoom",
	SegmentedLibraryRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
