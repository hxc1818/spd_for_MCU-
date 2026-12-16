// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// LibraryRingExitRoom (SPN v4.0.3). See LibraryRingExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/LibraryRingExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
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
namespace exit {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"LibraryRingExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. LibraryRingRoom's C++ constructor already made that single
// draw with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
LibraryRingExitRoom::LibraryRingExitRoom() : LibraryRingRoom(LibraryRingRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 13); }
// (:36-39)
int LibraryRingExitRoom::minWidth() const {
	return spd::Math::max(LibraryRingRoom::minWidth(), 13);
}

// Java: @Override public int minHeight() (:41-43)
int LibraryRingExitRoom::minHeight() const {
	return spd::Math::max(LibraryRingRoom::minHeight(), 13);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:46-48)
std::array<float, 3> LibraryRingExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:51-53)
bool LibraryRingExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:56-84)
void LibraryRingExitRoom::paint(Level& level) {
	LibraryRingRoom::paint(level);

	Painter::fill(level, *this, 5, Terrain::EMPTY_SP);

	Point p = center();
	Painter::set(level, p, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, level.pointToCell(p),
		features::LevelTransition::Type::REGULAR_EXIT));

	// Java: Carpet carpet = new Carpet();
	//       carpet.setRect(left+5, top+5, width()-10, height()-10);
	//       carpet.overrideTile(level, p.x, p.y, Carpet.SKIP);
	//       level.customTiles.add(carpet);
	// Carpet is an unported pure-visual CustomTilemap (no RNG, no terrain
	// writes); the terrain paint above is the real level state.

	int dirX = 0, dirY = 0;
	if (Random::Int(2) == 0) {
		dirX = Random::Int(2) == 0 ? +1 : -1;
	} else {
		dirY = Random::Int(2) == 0 ? +1 : -1;
	}

	p.x += dirX;
	p.y += dirY;
	while (mapAt(level, level.pointToCell(p)) != Terrain::EMPTY) {
		Painter::set(level, p, Terrain::EMPTY_SP);
		p.x += dirX;
		p.y += dirY;
	}
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:87-89)
bool LibraryRingExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return LibraryRingRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* LibraryRingExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredLibraryRingExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"LibraryRingExitRoom",
	LibraryRingExitRoom);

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
