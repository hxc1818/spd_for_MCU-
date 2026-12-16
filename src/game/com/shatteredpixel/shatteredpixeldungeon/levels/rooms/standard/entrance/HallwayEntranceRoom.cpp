// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// HallwayEntranceRoom (SPN v4.0.3). See HallwayEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/HallwayEntranceRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

using spd::game::com::watabou::utils::Point;

// Java: @Override public boolean isEntrance() { return true; }
bool HallwayEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level) (:38-...)
//   super.paint(level);
//   int entrance = -1;
//   for (Point p : getPoints()) if (level.map[level.pointToCell(p)] ==
//       Terrain.ENTRANCE_SP) { entrance = level.pointToCell(p); break; }
//   level.transitions.add(new LevelTransition(level, entrance,
//       LevelTransition.Type.REGULAR_ENTRANCE));
void HallwayEntranceRoom::paint(Level& level) {
	HallwayRoom::paint(level);

	// Java keeps -1 if no ENTRANCE_SP is found and still builds the
	// transition with it; LevelTransition then converts -1 to a Point like
	// Java's cellToPoint does.
	int entrance = -1;
	for (const auto& p : getPoints()) {
		if (level.map[static_cast<size_t>(level.pointToCell(p))] ==
		    Terrain::ENTRANCE_SP) {
			entrance = level.pointToCell(p);
			break;
		}
	}
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance,
		features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* HallwayEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredHallwayEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.HallwayEntranceRoom",
	HallwayEntranceRoom);

}  // namespace

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
