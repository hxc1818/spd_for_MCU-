// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossEntranceRoom (SPN v4.0.3). See SewerBossEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossEntranceRoom.h"

#include "compat/java_math.h"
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
namespace sewerboss {

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(super.minWidth(),7); }
// (:35-38)
int SewerBossEntranceRoom::minWidth() const {
	return spd::Math::max(EntranceRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:39-42)
int SewerBossEntranceRoom::minHeight() const {
	return spd::Math::max(EntranceRoom::minHeight(), 7);
}

// Java: public void paint(Level level) (:44-66)
void SewerBossEntranceRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::fill(level, left + 1, top + 1, width() - 2, 1, Terrain::WALL_DECO);
	Painter::fill(level, left + 1, top + 2, width() - 2, 1, Terrain::WATER);

	int entrance;
	do {
		entrance = level.pointToCell(random(3));
	} while (level.findMob(entrance) != nullptr);
	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance,
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	for (const auto& entry : connected.entries()) {
		const spd::Ref<Door>& door = entry.value;
		if (door == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"SewerBossEntranceRoom::paint(): connected room has no Door");
		}
		door->set(Door::Type::REGULAR);

		if (door->y == top || door->y == top + 1) {
			Painter::drawInside(level, *this, *door, 1, Terrain::WATER);
		}
	}
}

const char* SewerBossEntranceRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "SewerBossEntranceRoom";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossEntranceRoom",
	SewerBossEntranceRoom);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
