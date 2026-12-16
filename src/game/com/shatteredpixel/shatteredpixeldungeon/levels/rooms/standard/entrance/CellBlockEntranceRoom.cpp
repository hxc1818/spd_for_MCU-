// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// CellBlockEntranceRoom (SPN v4.0.3). See CellBlockEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CellBlockEntranceRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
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

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;

using painters::Painter;

// See the header: Java's virtual initialiser draws once with {0,1,0}.
CellBlockEntranceRoom::CellBlockEntranceRoom()
	: CellBlockRoom(CellBlockRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
std::array<float, 3> CellBlockEntranceRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool CellBlockEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void CellBlockEntranceRoom::paint(Level& level) {
	CellBlockRoom::paint(level);

	while (true) {
		Point p = random(3);

		if (level.map[static_cast<size_t>(level.pointToCell(p))] ==
		    Terrain::EMPTY_SP) {
			bool valid = true;
			for (int i : PathFinder::NEIGHBOURS8) {
				if (level.map[static_cast<size_t>(level.pointToCell(p) + i)] ==
				    Terrain::DOOR) {
					valid = false;
				}
			}

			if (valid) {
				int entrance = level.pointToCell(p);
				Painter::set(level, entrance, Terrain::ENTRANCE_SP);

				level.transitions.add(spd::makeRef<features::LevelTransition>(
					level, entrance,
					features::LevelTransition::Type::REGULAR_ENTRANCE));
				return;
			}
		}
	}
}

const char* CellBlockEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCellBlockEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CellBlockEntranceRoom",
	CellBlockEntranceRoom);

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
