// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// ChasmBridgeEntranceRoom (SPN v4.0.3). See ChasmBridgeEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/ChasmBridgeEntranceRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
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
namespace entrance {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
int ChasmBridgeEntranceRoom::minWidth() const {
	return spd::Math::max(7, ChasmBridgeRoom::minWidth());
}

// Java: @Override public int minHeight() { return Math.max(7, super.minHeight()); }
int ChasmBridgeEntranceRoom::minHeight() const {
	return spd::Math::max(7, ChasmBridgeRoom::minHeight());
}

// Java: @Override public boolean isEntrance() { return true; }
bool ChasmBridgeEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void ChasmBridgeEntranceRoom::paint(Level& level) {
	ChasmBridgeRoom::paint(level);

	int entrance;
	do {
		entrance = level.pointToCell(random(2));
		// Java dereferences spaceRect in the loop condition; paint() above has
		// just set it. Checking here keeps Java's draw-before-NPE order.
		if (!spaceRect.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"ChasmBridgeEntranceRoom::paint(): spaceRect is null");
		}
	} while (spaceRect->inside(level.cellToPoint(entrance)) ||
	         level.findMob(entrance) != nullptr);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, entrance + i, Terrain::EMPTY);
	}

	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* ChasmBridgeEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredChasmBridgeEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.ChasmBridgeEntranceRoom",
	ChasmBridgeEntranceRoom);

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
