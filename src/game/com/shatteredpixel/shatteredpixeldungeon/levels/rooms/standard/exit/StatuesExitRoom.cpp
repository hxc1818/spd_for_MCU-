// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.StatuesExitRoom
// (SPN v4.0.3). See StatuesExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/StatuesExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"StatuesExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {3,1,0} table. StatuesRoom's C++ constructor already made that single draw
// with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
StatuesExitRoom::StatuesExitRoom() : StatuesRoom(StatuesRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
// (:35-38)
std::array<float, 3> StatuesExitRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:40-43)
bool StatuesExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:45-93)
void StatuesExitRoom::paint(Level& level) {
	StatuesRoom::paint(level);

	int exit = -1;
	if (width() >= 11 || height() >= 11) {
		Point c = center();
		exit = level.pointToCell(c);

		// Java: Carpet carpet = new Carpet();
		Rect carpetRect(c.x - 1, c.y - 1, c.x + 1, c.y + 1);
		if (width() % 2 == 0) {
			if (c.x < (left + right) / 2.0f) {
				carpetRect.right++;
			} else {
				carpetRect.left--;
			}
		}
		if (height() % 2 == 0) {
			if (c.y < (top + bottom) / 2.0f) {
				carpetRect.bottom++;
			} else {
				carpetRect.top--;
			}
		}

		for (const Point& p : carpetRect.getPoints()) {
			if (mapAt(level, level.pointToCell(p)) != Terrain::STATUE) {
				Painter::set(level, p, Terrain::EMPTY_DECO);
			}
		}

		// Java: carpet.setRect(carpetRect.left, carpetRect.top,
		//                      carpetRect.width()+1, carpetRect.height()+1);
		//       carpet.overrideTile(exit, level, Carpet.SKIP);
		//       level.customTiles.add(0, carpet); // so other carpets are on top
		// Carpet is an unported pure-visual CustomTilemap (no RNG, no terrain
		// writes), so this block is omitted.
	} else {
		// already have an exit placed in this case
		for (const Point& p : getPoints()) {
			if (mapAt(level, level.pointToCell(p)) == Terrain::EXIT) {
				exit = level.pointToCell(p);
				break;
			}
		}
	}

	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:95-98)
bool StatuesExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StatuesRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* StatuesExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredStatuesExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"StatuesExitRoom",
	StatuesExitRoom);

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
