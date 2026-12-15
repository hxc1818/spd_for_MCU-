// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ArmoryRoom
// (SPN v4.0.3). See ArmoryRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ArmoryRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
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
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Item;

namespace {

// Java: TrinketCatalyst.class -- resolved through the registry by name.
const char* const kTrinketCatalyst =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";

// Java dereferences entrance() directly (a null Door is an NPE there, and an
// empty connection map is a NoSuchElementException before that).
spd::Ref<Room::Door> entranceOrThrow(const SpecialRoom& room,
                                    const char* where) {
	const spd::Ref<Room::Door> door = room.entrance();
	if (door == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: no entrance Door connected (SpecialRoom::entrance)", where);
	}
	return door;
}

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ArmoryRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: private static float[] prizeCats; (:82)
float ArmoryRoom::prizeCats[4] = {1, 1, 1, 1};

// Java: public void paint( Level level ) (:38-79)
void ArmoryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "ArmoryRoom::paint");
	Point statue;
	bool hasStatue = false;
	if (entrance->x == left) {
		statue.set(right - 1, Random::Int(2) == 0 ? top + 1 : bottom - 1);
		hasStatue = true;
	} else if (entrance->x == right) {
		statue.set(left + 1, Random::Int(2) == 0 ? top + 1 : bottom - 1);
		hasStatue = true;
	} else if (entrance->y == top) {
		statue.set(Random::Int(2) == 0 ? left + 1 : right - 1, bottom - 1);
		hasStatue = true;
	} else if (entrance->y == bottom) {
		statue.set(Random::Int(2) == 0 ? left + 1 : right - 1, top + 1);
		hasStatue = true;
	}
	if (hasStatue) {
		Painter::set(level, statue, Terrain::STATUE);
	}

	const int n = Random::IntRange(2, 3);
	// Java: prizeCats = new float[]{1,1,1,1};
	for (int i = 0; i < 4; i++) {
		prizeCats[i] = 1.0f;
	}
	for (int i = 0; i < n; i++) {
		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY ||
		         level.heaps.get(pos) != nullptr);
		level.drop(prize(level), pos);
	}

	// Java: Item cata = level.findPrizeItem(TrinketCatalyst.class);
	const spd::Class* const catalystClass = spd::findClass(kTrinketCatalyst);
	spd::Ref<Item> cata;
	if (catalystClass == nullptr) {
		// TODO(TrinketCatalyst): the class has no registry entry, so Java's
		// class literal cannot be named. Nothing can be in the prize list as
		// a catalyst either, so the lookup result is null.
	} else {
		cata = level.findPrizeItem(catalystClass);
	}
	if (cata != nullptr) {
		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY ||
		         level.heaps.get(pos) != nullptr);
		level.drop(cata, pos);
	}

	entrance->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

// Java: private static Item prize( Level level ) (:83-96)
spd::Ref<Item> ArmoryRoom::prize(Level& level) {
	(void)level;
	// Java: int index = Random.chances(prizeCats);
	const int index = Random::chances(prizeCats, 4);
	// Java: prizeCats[index] = 0; -- an index of -1 (all categories used)
	// throws ArrayIndexOutOfBoundsException in Java.
	if (index < 0 || index >= 4) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ArmoryRoom::prize: prizeCats index %d (length 4)", index);
	}
	prizeCats[index] = 0.0f;
	switch (index) {
	case 0: {
		// Java: return new Bomb().random();
		const spd::Ref<items::bombs::Bomb> bomb =
			spd::makeRef<items::bombs::Bomb>();
		Item& rolled = bomb->random();
		if (&rolled != static_cast<Item*>(bomb.get())) {
			// Java returns the fresh item; the port's Item::random() has no
			// owning return type yet (Bomb::random documents the refusal).
			spd::throwJavaException(
				"UnsupportedOperationException",
				"ArmoryRoom::prize: Bomb::random returned another item, "
				"which the port cannot own");
		}
		return bomb;
	}
	case 1:
		// Java: return Generator.randomWeapon();
		return Generator::randomWeapon();
	case 2:
		// Java: return Generator.randomArmor();
		return Generator::randomArmor();
	case 3:
	default:
		// Java: return Generator.randomMissile();
		return Generator::randomMissile();
	}
}

bool ArmoryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* ArmoryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ArmoryRoom",
	ArmoryRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
