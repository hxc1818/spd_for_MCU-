// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// LibraryHallEntranceRoom (SPN v4.0.3). See LibraryHallEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/LibraryHallEntranceRoom.h"

#include "compat/compat.h"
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
namespace entrance {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

// Java: @Override public boolean isEntrance() { return true; }
bool LibraryHallEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
//   super.paint(level);
//   while (true){
//       Point p = random(2);
//       if (level.map[level.pointToCell(p)] == Terrain.REGION_DECO){
//           int entrance = level.pointToCell(p);
//           Painter.set(level, entrance, Terrain.ENTRANCE);
//           level.transitions.add(new LevelTransition(level, entrance,
//               LevelTransition.Type.REGULAR_ENTRANCE));
//           return;
//       }
//   }
void LibraryHallEntranceRoom::paint(Level& level) {
	LibraryHallRoom::paint(level);

	while (true) {
		Point p = random(2);

		if (level.map[static_cast<size_t>(level.pointToCell(p))] ==
		    Terrain::REGION_DECO) {
			int entrance = level.pointToCell(p);
			Painter::set(level, entrance, Terrain::ENTRANCE);

			level.transitions.add(spd::makeRef<features::LevelTransition>(
				level, entrance,
				features::LevelTransition::Type::REGULAR_ENTRANCE));
			return;
		}
	}
}

const char* LibraryHallEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredLibraryHallEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryHallEntranceRoom",
	LibraryHallEntranceRoom);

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
