// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretSummoningRoom (SPN v4.0.3). See SecretSummoningRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretSummoningRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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
namespace secret {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretSummoningRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int maxWidth() (:37-40)
int SecretSummoningRoom::maxWidth() const {
	return 8;
}

// Java: @Override public int maxHeight() (:42-45)
int SecretSummoningRoom::maxHeight() const {
	return 8;
}

// Java: @Override public void paint(Level level) (:47-72)
void SecretSummoningRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::SECRET_TRAP);

	const Point centerPoint = this->center();
	const spd::Ref<items::Heap> heap =
		level.drop(items::Generator::random(), level.pointToCell(centerPoint));
	if (heap == nullptr) {
		// Java: level.drop(...).setHauntedIfCursed() -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"SecretSummoningRoom::paint(): Level::drop returned null");
	}
	heap->setHauntedIfCursed().type = items::Heap::Type::SKELETON;

	// TODO(TrapMechanism): not ported at this commit -- Java reads
	//   TrapMechanism.revealHiddenTrapChance() into revealedChance here.
	// TODO(Level::setTrap): not in the C++ Level API at this commit -- Java
	//   places a SummoningTrap().reveal() (and paints TRAP) once revealInc
	//   reaches 1, otherwise a SummoningTrap().hide().
	float revealInc = 0;
	for (const Point& p : getPoints()) {
		const int cell = level.pointToCell(p);
		if (mapAt(level, cell) == Terrain::SECRET_TRAP) {
			// revealInc += revealedChance;
			// if (revealInc >= 1) {
			//     level.setTrap(new SummoningTrap().reveal(), cell);
			//     Painter.set(level, cell, Terrain.TRAP);
			//     revealInc--;
			// } else {
			//     level.setTrap(new SummoningTrap().hide(), cell);
			// }
			(void)revealInc;
		}
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretSummoningRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretSummoningRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretSummoningRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretSummoningRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretSummoningRoom",
	SecretSummoningRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
