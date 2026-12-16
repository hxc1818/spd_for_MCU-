// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// StatueLineExitRoom (SPN v4.0.3). See StatueLineExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/StatueLineExitRoom.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:34-37)
int StatueLineExitRoom::minWidth() const {
	return spd::Math::max(7, StatueLineRoom::minWidth());
}

// Java: @Override public int minHeight() (:39-41)
int StatueLineExitRoom::minHeight() const {
	return spd::Math::max(7, StatueLineRoom::minHeight());
}

// Java: @Override public boolean isExit() { return true; } (:43-46)
bool StatueLineExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:48-59)
void StatueLineExitRoom::paint(Level& level) {
	StatueLineRoom::paint(level);

	int exit;
	do {
		exit = level.pointToCell(random(3));
	} while (level.findMob(exit) != nullptr);

	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:61-64)
bool StatueLineExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return StatueLineRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* StatueLineExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredStatueLineExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"StatueLineExitRoom",
	StatueLineExitRoom);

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
