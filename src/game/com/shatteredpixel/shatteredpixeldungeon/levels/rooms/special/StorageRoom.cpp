// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StorageRoom
// (SPN v4.0.3). See StorageRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StorageRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Heap;
using items::Item;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StorageRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: private static Item prize( Level level ) (:60-74)
spd::Ref<Item> prize(Level& level) {
	if (Random::Int(3) != 0) {
		spd::Ref<Item> found = level.findPrizeItem();
		if (found != nullptr) {
			return found;
		}
	}

	const Generator::Category categories[] = {
		Generator::Category::POTION, Generator::Category::SCROLL,
		Generator::Category::FOOD, Generator::Category::GOLD};
	return Generator::random(Random::oneOf(categories, 4));
}

}  // namespace

// Java: public void paint( Level level ) (:35-58)
void StorageRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	bool honeyPot = Random::Int(2) == 0;

	int n = Random::IntRange(3, 4);
	for (int i = 0; i < n; i++) {
		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
		         level.heaps.get(pos) != nullptr);
		// TODO(Level::drop): not implemented at this commit (Item/Heap
		// placement) -- both drops below abort after the draw Java makes
		// before them.
		if (honeyPot) {
			// Java: level.drop( new Honeypot(), pos );
			(void)level.drop(spd::makeRef<items::Honeypot>(), pos);
			honeyPot = false;
		} else {
			// Java: level.drop( prize(level), pos );
			(void)level.drop(prize(level), pos);
		}
	}

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: entrance().set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "StorageRoom::paint(): no entrance Door");
	}
	door->set(Door::Type::BARRICADE);
	level.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfLiquidFlame>());
}

const char* StorageRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool StorageRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStorageRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"StorageRoom",
	StorageRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
