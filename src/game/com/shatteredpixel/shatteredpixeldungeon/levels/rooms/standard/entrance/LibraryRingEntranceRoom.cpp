// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// LibraryRingEntranceRoom (SPN v4.0.3). See LibraryRingEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/LibraryRingEntranceRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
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

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// See the header: Java's virtual initialiser draws once with {0,1,0}.
LibraryRingEntranceRoom::LibraryRingEntranceRoom()
	: LibraryRingRoom(LibraryRingRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 13); }
int LibraryRingEntranceRoom::minWidth() const {
	return spd::Math::max(LibraryRingRoom::minWidth(), 13);
}

// Java: @Override public int minHeight() { return Math.max(super.minHeight(), 13); }
int LibraryRingEntranceRoom::minHeight() const {
	return spd::Math::max(LibraryRingRoom::minHeight(), 13);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
std::array<float, 3> LibraryRingEntranceRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool LibraryRingEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void LibraryRingEntranceRoom::paint(Level& level) {
	LibraryRingRoom::paint(level);

	Painter::fill(level, *this, 5, Terrain::EMPTY_SP);

	Point p = center();
	Painter::set(level, p, Terrain::ENTRANCE_SP);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, level.pointToCell(p),
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	spd::Ref<tiles::custom::Carpet> carpet =
		spd::makeRef<tiles::custom::Carpet>();
	carpet->setRect(left + 5, top + 5, width() - 10, height() - 10);
	carpet->overrideTile(level, p.x, p.y,
	                    tiles::custom::Carpet::CITY_ENTRANCE);
	level.customTiles.add(carpet);

	int dirX = 0;
	int dirY = 0;
	if (Random::Int(2) == 0) {
		dirX = Random::Int(2) == 0 ? +1 : -1;
	} else {
		dirY = Random::Int(2) == 0 ? +1 : -1;
	}

	p.x += dirX;
	p.y += dirY;
	// Java indexes level.map unchecked and throws ArrayIndexOutOfBoundsException
	// at the border; do the same instead of reading out of bounds.
	while (true) {
		const int cell = level.pointToCell(p);
		if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"LibraryRingEntranceRoom::paint(): centre walk left the map at "
				"%d", cell);
		}
		if (level.map[static_cast<size_t>(cell)] == Terrain::EMPTY) {
			break;
		}
		Painter::set(level, p, Terrain::EMPTY_SP);
		p.x += dirX;
		p.y += dirY;
	}
}

const char* LibraryRingEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredLibraryRingEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryRingEntranceRoom",
	LibraryRingEntranceRoom);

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
