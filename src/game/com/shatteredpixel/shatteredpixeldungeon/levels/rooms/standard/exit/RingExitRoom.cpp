// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RingExitRoom
// (SPN v4.0.3). See RingExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RingExitRoom.h"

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
// {0,1,0} table. RingRoom's C++ constructor already made that single draw with
// its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
RingExitRoom::RingExitRoom() : RingRoom(RingRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:33-36)
std::array<float, 3> RingExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:38-41)
bool RingExitRoom::isExit() const {
	return true;
}

// Java: @Override protected int centerDecoTiles() { return Terrain.EMPTY_SP; }
// (:43-45)
int RingExitRoom::centerDecoTiles() {
	return Terrain::EMPTY_SP;
}

// Java: @Override protected void placeCenterDetail(Level level, int pos)
//   { Painter.set(level, pos, Terrain.EXIT); level.transitions.add(...); }
// (:47-51)
void RingExitRoom::placeCenterDetail(Level& level, int pos) {
	Painter::set(level, pos, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, pos, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:53-56)
bool RingExitRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	return RingRoom::canPlaceCharacter(p, l) && l.pointToCell(p) != l.exit();
}

const char* RingExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRingExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"RingExitRoom",
	RingExitRoom);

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
