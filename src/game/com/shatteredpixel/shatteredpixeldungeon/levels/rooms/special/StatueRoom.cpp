// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom
// (SPN v4.0.3). See StatueRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StatueRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

// Java: public void paint( Level level ) (:34-73)
void StatueRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Point c = center();
	int cx = c.x;
	int cy = c.y;

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: door.set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "StatueRoom::paint(): no entrance Door");
	}

	door->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));

	if (door->x == left) {
		Painter::fill(level, right - 1, top + 1, 1, height() - 2,
		              Terrain::STATUE);
		cx = right - 2;
	} else if (door->x == right) {
		Painter::fill(level, left + 1, top + 1, 1, height() - 2,
		              Terrain::STATUE);
		cx = left + 2;
	} else if (door->y == top) {
		Painter::fill(level, left + 1, bottom - 1, width() - 2, 1,
		              Terrain::STATUE);
		cy = bottom - 2;
	} else if (door->y == bottom) {
		Painter::fill(level, left + 1, top + 1, width() - 2, 1,
		              Terrain::STATUE);
		cy = top + 2;
	}

	spd::Ref<actors::mobs::Statue> statue = actors::mobs::Statue::random();
	statue->pos = cx + cy * level.width();
	level.mobs.add(statue);
}

const char* StatueRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool StatueRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStatueRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom",
	StatueRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
