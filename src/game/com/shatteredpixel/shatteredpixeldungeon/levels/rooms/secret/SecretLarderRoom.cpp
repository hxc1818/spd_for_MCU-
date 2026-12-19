// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretLarderRoom
// (SPN v4.0.3). See SecretLarderRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLarderRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Pasty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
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

using actors::buffs::Hunger;
using painters::Painter;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretLarderRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int minHeight() (:37-40)
int SecretLarderRoom::minHeight() const {
	return 6;
}

// Java: @Override public int minWidth() (:42-45)
int SecretLarderRoom::minWidth() const {
	return 6;
}

// Java: @Override public void paint(Level level) (:47-78)
void SecretLarderRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	const Point c = center();

	Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::WATER);
	Painter::set(level, c, Terrain::GRASS);

	{
		const spd::Ref<plants::BlandfruitBush::Seed> seed =
			spd::makeRef<plants::BlandfruitBush::Seed>();
		level.plant(*seed, level.pointToCell(c));
	}

	const int extraFood = spd::Math::toInt(Hunger::STARVING - Hunger::HUNGRY) *
	                      (1 + Dungeon::depth / 5);

	int remainingFood = extraFood;
	while (remainingFood > 0) {
		spd::Ref<items::food::Food> food;
		if (remainingFood >= spd::Math::toInt(Hunger::STARVING)) {
			food = spd::makeRef<items::food::Pasty>();
			remainingFood -= spd::Math::toInt(Hunger::STARVING);
		} else {
			food = spd::makeRef<items::food::ChargrilledMeat>();
			remainingFood -=
				spd::Math::toInt(Hunger::STARVING - Hunger::HUNGRY);
		}
		int foodPos;
		do {
			foodPos = level.pointToCell(random());
		} while (mapAt(level, foodPos) != Terrain::EMPTY_SP ||
		         level.heaps.get(foodPos) != nullptr);
		level.drop(food, foodPos);
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretLarderRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretLarderRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretLarderRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretLarderRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLarderRoom",
	SecretLarderRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
