// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretHoardRoom
// (SPN v4.0.3). See SecretHoardRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoardRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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

constexpr const char* kRockfallTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap";
constexpr const char* kDisintegrationTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap";
constexpr const char* kPoisonDartTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap";

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretHoardRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public void paint(Level level) (:40-77)
void SecretHoardRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const char* trapClassName;
	if (Random::Int(2) == 0) {
		trapClassName = kRockfallTrapName;
	} else if (Dungeon::depth >= 10) {
		trapClassName = kDisintegrationTrapName;
	} else {
		trapClassName = kPoisonDartTrapName;
	}

	int goldPos;
	// half of the internal space of the room
	const int totalGold = ((width() - 2) * (height() - 2)) / 2;

	// no matter how much gold it drops, roughly equals 8 gold stacks.
	const float goldRatio = 8 / static_cast<float>(totalGold);
	for (int i = 0; i < totalGold; i++) {
		do {
			goldPos = level.pointToCell(random());
		} while (level.heaps.get(goldPos) != nullptr);
		const spd::Ref<items::Item> gold = spd::makeRef<items::Gold>();
		gold->random();
		gold->quantity(
			spd::Math::round(static_cast<float>(gold->quantity()) * goldRatio));
		level.drop(gold, goldPos);
	}

	for (const Point& p : getPoints()) {
		const int cell = level.pointToCell(p);
		if (Random::Int(2) == 0 &&
		    mapAt(level, cell) == Terrain::EMPTY) {
			// Java: level.setTrap(Reflection.newInstance(trapClass).reveal(),
			//                       level.pointToCell(p));
			const spd::Ref<spd::Bundlable> raw(spd::newInstance(trapClassName));
			if (raw == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SecretHoardRoom::paint(): no trap class %s",
					trapClassName);
			}
			const spd::Ref<traps::Trap> trap =
				std::static_pointer_cast<traps::Trap>(raw);
			trap->reveal();
			// Level::setTrap is not in the C++ Level API at this commit; its
			// non-visual body (Level.java:1100-1109) is reproduced from the
			// ported pieces (the PrisonBossLevel.cpp convention).
			level.traps.remove(cell);
			trap->set(cell);
			level.traps.put(cell, trap);
			scenes::GameScene::updateMap(cell);
			Painter::set(level, p, Terrain::TRAP);
		}
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretHoardRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
}

// Java: @Override public boolean canPlaceTrap(Point p) (:79-82)
bool SecretHoardRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

bool SecretHoardRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretHoardRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretHoardRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoardRoom",
	SecretHoardRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
