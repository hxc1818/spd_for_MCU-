// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RuinsExitRoom
// (SPN v4.0.3). See RuinsExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RuinsExitRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::PathFinder;

using painters::Painter;

namespace {

// Java map[...] throws on a bad index; C++ vector[] would be UB.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"RuinsExitRoom: map index %d, map %d", cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {2,1,0} table. RuinsRoom's C++ constructor already made that single draw
// with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
RuinsExitRoom::RuinsExitRoom() : RuinsRoom(RuinsRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:34-37)
int RuinsExitRoom::minWidth() const {
	return spd::Math::max(RuinsRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:39-42)
int RuinsExitRoom::minHeight() const {
	return spd::Math::max(RuinsRoom::minHeight(), 7);
}

// Java: @Override public boolean isExit() { return true; } (:44-47)
bool RuinsExitRoom::isExit() const {
	return true;
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
// (:49-52)
std::array<float, 3> RuinsExitRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: @Override public void paint(Level level) (:54-84)
void RuinsExitRoom::paint(Level& level) {
	RuinsRoom::paint(level);

	int exit;
	int tries = 30;
	bool valid;
	do {
		exit = level.pointToCell(random(2));

		// need extra logic here as these rooms can spawn small and cramped in
		// very rare cases
		if (tries-- > 0) {
			valid = mapAt(level, exit) != Terrain::WALL &&
			        level.findMob(exit) == nullptr;
		} else {
			valid = false;
			for (int i : PathFinder::NEIGHBOURS4) {
				if (mapAt(level, exit + i) != Terrain::WALL &&
				    mapAt(level, exit + i) != Terrain::REGION_DECO) {
					valid = true;
				}
			}
			valid = valid && level.findMob(exit) == nullptr;
		}
	} while (!valid);
	Painter::set(level, exit, Terrain::EXIT);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, exit + i, Terrain::EMPTY);
	}

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:86-89)
bool RuinsExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return RuinsRoom::canPlaceCharacter(p, l) && l.pointToCell(p) != l.exit();
}

const char* RuinsExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRuinsExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"RuinsExitRoom",
	RuinsExitRoom);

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
