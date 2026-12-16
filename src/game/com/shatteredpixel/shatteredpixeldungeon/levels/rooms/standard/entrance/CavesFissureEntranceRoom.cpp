// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// CavesFissureEntranceRoom (SPN v4.0.3). See CavesFissureEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CavesFissureEntranceRoom.h"

#include "compat/compat.h"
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

// Java's virtual initialiser draws once with {3,1,0}; see the header.
CavesFissureEntranceRoom::CavesFissureEntranceRoom()
	: CavesFissureRoom(CavesFissureRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
std::array<float, 3> CavesFissureEntranceRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool CavesFissureEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void CavesFissureEntranceRoom::paint(Level& level) {
	CavesFissureRoom::paint(level);

	int entrance;
	do {
		entrance = level.pointToCell(random(2));
	} while (level.map[static_cast<size_t>(entrance)] == Terrain::CHASM ||
	         level.map[static_cast<size_t>(entrance)] == Terrain::EMPTY_SP ||
	         level.findMob(entrance) != nullptr);

	for (int i : PathFinder::NEIGHBOURS4) {
		if (level.map[static_cast<size_t>(entrance + i)] == Terrain::CHASM) {
			Painter::set(level, entrance + i, Terrain::EMPTY);
		}
	}

	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* CavesFissureEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredCavesFissureEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CavesFissureEntranceRoom",
	CavesFissureEntranceRoom);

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
