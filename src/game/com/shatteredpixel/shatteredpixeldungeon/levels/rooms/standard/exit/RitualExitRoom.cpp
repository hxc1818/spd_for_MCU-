// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RitualExitRoom
// (SPN v4.0.3). See RitualExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RitualExitRoom.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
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
namespace exit {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

// CONSTRUCTOR DEVIATION: Java's initialiser draws once with this class's
// {0,1,0} table. RitualRoom's C++ constructor already made that single draw
// with its own table and offers no DeferSizeCat entry point, so a second
// setSizeCat() here would desync the RNG. Keep the base draw.
RitualExitRoom::RitualExitRoom() : RitualRoom(RitualRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
// (:33-36)
std::array<float, 3> RitualExitRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isExit() { return true; } (:38-41)
bool RitualExitRoom::isExit() const {
	return true;
}

// Java: @Override protected void placeloot(Level level, Point p) (:43-47)
void RitualExitRoom::placeloot(Level& level, const Point& p) {
	Painter::set(level, p, Terrain::EXIT);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, level.pointToCell(p),
		features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:49-52)
bool RitualExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return RitualRoom::canPlaceCharacter(p, l) &&
	       l.pointToCell(p) != l.exit();
}

const char* RitualExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRitualExitRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
	"RitualExitRoom",
	RitualExitRoom);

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
