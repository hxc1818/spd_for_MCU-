// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RingEntranceRoom (SPN v4.0.3). See RingEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RingEntranceRoom.h"

#include "compat/compat.h"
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
namespace standard {
namespace entrance {

using painters::Painter;

// See the header: Java's virtual initialiser draws once with {0,1,0}.
RingEntranceRoom::RingEntranceRoom()
	: RingRoom(RingRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
std::array<float, 3> RingEntranceRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool RingEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override protected int centerDecoTiles() { return Terrain.EMPTY_SP; }
int RingEntranceRoom::centerDecoTiles() {
	return Terrain::EMPTY_SP;
}

// Java: @Override protected void placeCenterDetail(Level level, int pos)
//   Painter.set(level, pos, Terrain.ENTRANCE_SP);
//   level.transitions.add(new LevelTransition(level, pos,
//       LevelTransition.Type.REGULAR_ENTRANCE));
void RingEntranceRoom::placeCenterDetail(Level& level, int pos) {
	Painter::set(level, pos, Terrain::ENTRANCE_SP);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, pos, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* RingEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRingEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RingEntranceRoom",
	RingEntranceRoom);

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
