// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretArtilleryRoom (SPN v4.0.3). See SecretArtilleryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretArtilleryRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretArtilleryRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public void paint(Level level) (:33-54)
void SecretArtilleryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	// Java evaluates center() once here; it can draw Random.Int(2)s.
	const Point c = center();
	Painter::set(level, c, Terrain::STATUE_SP);

	for (int i = 0; i < 3; i++) {
		int itemPos;
		do {
			itemPos = level.pointToCell(random());
		} while (mapAt(level, itemPos) != Terrain::EMPTY_SP ||
		         level.heaps.get(itemPos) != nullptr);

		if (i == 0) {
			level.drop(spd::makeRef<items::bombs::Bomb::DoubleBomb>(), itemPos);
		} else {
			level.drop(items::Generator::randomMissile(true), itemPos);
		}
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretArtilleryRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretArtilleryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretArtilleryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretArtilleryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretArtilleryRoom",
	SecretArtilleryRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
