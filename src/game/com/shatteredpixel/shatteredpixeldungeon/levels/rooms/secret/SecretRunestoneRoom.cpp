// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretRunestoneRoom (SPN v4.0.3). See SecretRunestoneRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRunestoneRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"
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
		                        "SecretRunestoneRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public void paint(Level level) (:34-84)
void SecretRunestoneRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretRunestoneRoom::paint(): no entrance Door connected");
	}
	const Point centerPoint = this->center();

	if (entranceDoor->x == left || entranceDoor->x == right) {
		Painter::drawLine(level, Point(centerPoint.x, top + 1),
		                  Point(centerPoint.x, bottom - 1), Terrain::BOOKSHELF);
		if (entranceDoor->x == left) {
			Painter::fill(level, centerPoint.x + 1, top + 1,
			              right - centerPoint.x - 1, height() - 2,
			              Terrain::EMPTY_SP);
		} else {
			Painter::fill(level, left + 1, top + 1, centerPoint.x - left - 1,
			              height() - 2, Terrain::EMPTY_SP);
		}
	} else {
		Painter::drawLine(level, Point(left + 1, centerPoint.y),
		                  Point(right - 1, centerPoint.y), Terrain::BOOKSHELF);
		if (entranceDoor->y == top) {
			Painter::fill(level, left + 1, centerPoint.y + 1, width() - 2,
			              bottom - centerPoint.y - 1, Terrain::EMPTY_SP);
		} else {
			Painter::fill(level, left + 1, top + 1, width() - 2,
			              centerPoint.y - top - 1, Terrain::EMPTY_SP);
		}
	}

	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfLiquidFlame>());

	int dropPos;

	do {
		dropPos = level.pointToCell(random());
	} while (mapAt(level, dropPos) != Terrain::EMPTY);
	level.drop(items::Generator::randomUsingDefaults(
	               items::Generator::Category::STONE),
	           dropPos);

	do {
		dropPos = level.pointToCell(random());
	} while (mapAt(level, dropPos) != Terrain::EMPTY ||
	         level.heaps.get(dropPos) != nullptr);
	level.drop(items::Generator::randomUsingDefaults(
	               items::Generator::Category::STONE),
	           dropPos);

	do {
		dropPos = level.pointToCell(random());
	} while (mapAt(level, dropPos) != Terrain::EMPTY_SP);
	level.drop(spd::makeRef<items::stones::StoneOfEnchantment>(), dropPos);

	entranceDoor->set(Door::Type::HIDDEN);
}

// Java: @Override public boolean canPlaceWater(Point p) (:86-89)
bool SecretRunestoneRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:91-94)
bool SecretRunestoneRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:96-99)
bool SecretRunestoneRoom::canPlaceCharacter(const Point& p,
                                            Level& l) const {
	return Room::canPlaceCharacter(p, l) &&
	       mapAt(l, l.pointToCell(p)) != Terrain::EMPTY_SP;
}

bool SecretRunestoneRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretRunestoneRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretRunestoneRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretRunestoneRoom",
	SecretRunestoneRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
