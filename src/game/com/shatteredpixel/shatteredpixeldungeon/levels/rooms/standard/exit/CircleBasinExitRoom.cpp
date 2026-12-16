// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleBasinExitRoom (SPN v4.0.3). See CircleBasinExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleBasinExitRoom.h"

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

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. CircleBasinRoom's C++ constructor already made that single
// draw with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
CircleBasinExitRoom::CircleBasinExitRoom() : CircleBasinRoom(CircleBasinRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:33-36)
std::array<float, 3> CircleBasinExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:38-41)
bool CircleBasinExitRoom::isExit() const {
	return true;
}

// Java: @Override public void paint(Level level) (:43-51)
void CircleBasinExitRoom::paint(Level& level) {
	CircleBasinRoom::paint(level);

	const int exit = level.pointToCell(center());
	Painter::set(level, exit, Terrain::EXIT);

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:53-56)
bool CircleBasinExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return CircleBasinRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* CircleBasinExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCircleBasinExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"CircleBasinExitRoom",
	CircleBasinExitRoom);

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
