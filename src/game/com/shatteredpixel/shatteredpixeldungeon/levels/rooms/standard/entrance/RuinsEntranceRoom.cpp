// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RuinsEntranceRoom (SPN v4.0.3). See RuinsEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RuinsEntranceRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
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
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java's virtual initialiser draws once with {2,1,0}; see the header.
RuinsEntranceRoom::RuinsEntranceRoom()
	: RuinsRoom(RuinsRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
int RuinsEntranceRoom::minWidth() const {
	return spd::Math::max(RuinsRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() { return Math.max(super.minHeight(), 7); }
int RuinsEntranceRoom::minHeight() const {
	return spd::Math::max(RuinsRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
std::array<float, 3> RuinsEntranceRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool RuinsEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void RuinsEntranceRoom::paint(Level& level) {
	RuinsRoom::paint(level);

	int entrance;
	int tries = 30;
	bool valid = false;
	do {
		entrance = level.pointToCell(random(2));

		// need extra logic here as these rooms can spawn small and cramped in
		// very rare cases
		if (tries-- > 0) {
			valid = level.map[static_cast<size_t>(entrance)] != Terrain::WALL &&
			        level.findMob(entrance) == nullptr;
		} else {
			valid = false;
			for (int i : PathFinder::NEIGHBOURS4) {
				if (level.map[static_cast<size_t>(entrance + i)] !=
				        Terrain::WALL &&
				    level.map[static_cast<size_t>(entrance + i)] !=
				        Terrain::REGION_DECO) {
					valid = true;
				}
			}
			valid = valid && level.findMob(entrance) == nullptr;
		}
	} while (!valid);
	Painter::set(level, entrance, Terrain::ENTRANCE);

	for (int i : PathFinder::NEIGHBOURS8) {
		Painter::set(level, entrance + i, Terrain::EMPTY);
	}

	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* RuinsEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRuinsEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RuinsEntranceRoom",
	RuinsEntranceRoom);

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
