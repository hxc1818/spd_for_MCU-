// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// StatueLineEntranceRoom (SPN v4.0.3). See StatueLineEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/StatueLineEntranceRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
int StatueLineEntranceRoom::minWidth() const {
	return spd::Math::max(7, StatueLineRoom::minWidth());
}

// Java: @Override public int minHeight() { return Math.max(7, super.minHeight()); }
int StatueLineEntranceRoom::minHeight() const {
	return spd::Math::max(7, StatueLineRoom::minHeight());
}

// Java: @Override public boolean isEntrance() { return true; }
bool StatueLineEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void StatueLineEntranceRoom::paint(Level& level) {
	StatueLineRoom::paint(level);

	int entrance;
	do {
		entrance = level.pointToCell(random(3));
	} while (level.findMob(entrance) != nullptr);

	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* StatueLineEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredStatueLineEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.StatueLineEntranceRoom",
	StatueLineEntranceRoom);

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
