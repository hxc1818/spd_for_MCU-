// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RegionDecoBridgeEntranceRoom (SPN v4.0.3). See RegionDecoBridgeEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RegionDecoBridgeEntranceRoom.h"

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

// Java: @Override public int minWidth() { return Math.max(8, super.minWidth()); }
int RegionDecoBridgeEntranceRoom::minWidth() const {
	return spd::Math::max(8, RegionDecoBridgeRoom::minWidth());
}

// Java: @Override public int minHeight() { return Math.max(8, super.minHeight()); }
int RegionDecoBridgeEntranceRoom::minHeight() const {
	return spd::Math::max(8, RegionDecoBridgeRoom::minHeight());
}

// Java: @Override public boolean isEntrance() { return true; }
bool RegionDecoBridgeEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void RegionDecoBridgeEntranceRoom::paint(Level& level) {
	RegionDecoBridgeRoom::paint(level);

	int entrance;
	bool valid;
	do {
		valid = true;
		entrance = level.pointToCell(random(2));

		// Java dereferences spaceRect here; paint() above has just set it.
		// Checking after the draw keeps Java's draw-before-NPE order.
		if (spaceRect == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RegionDecoBridgeEntranceRoom::paint(): spaceRect is null");
		}

		if (spaceRect->inside(level.cellToPoint(entrance))) {
			valid = false;
		} else {
			for (int i : PathFinder::NEIGHBOURS8) {
				if (level.map[static_cast<size_t>(entrance + i)] ==
				    Terrain::REGION_DECO_ALT) {
					valid = false;
				}
			}
		}

	} while (!valid);

	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* RegionDecoBridgeEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRegionDecoBridgeEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoBridgeEntranceRoom",
	RegionDecoBridgeEntranceRoom);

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
