// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom
// (SPN v4.0.3). See PoolRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PoolRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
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
using items::Heap;
using items::Item;

namespace {

// Java: private static final int NPIRANHAS = 3; (:39)
constexpr int NPIRANHAS = 3;

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "PoolRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java's checked `(Weapon) prize` cast, spelled with the port's -fno-rtti
// type test so a wrong type raises ClassCastException instead of UB.
items::weapon::Weapon& weaponOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon")) {
		spd::throwJavaException("ClassCastException",
		                        "PoolRoom: prize is not a Weapon");
	}
	return static_cast<items::weapon::Weapon&>(*item);
}

// Java's checked `(Armor) prize` cast, same rule.
items::armor::Armor& armorOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor")) {
		spd::throwJavaException("ClassCastException",
		                        "PoolRoom: prize is not an Armor");
	}
	return static_cast<items::armor::Armor&>(*item);
}

// Java: private static Item prize( Level level ) (:102-143)
spd::Ref<Item> prize(Level& level) {
	spd::Ref<Item> prizeItem;

	// 33% chance for prize item
	if (Random::Int(3) == 0) {
		prizeItem = level.findPrizeItem();
		if (prizeItem != nullptr) {
			return prizeItem;
		}
	}

	// 1 floor set higher in probability, never cursed
	switch (Random::Int(5)) {
	case 0:
	case 1:
	default:
		prizeItem = Generator::randomWeapon((Dungeon::depth / 5) + 1);
		if (weaponOf(prizeItem).hasCurseEnchant()) {
			weaponOf(prizeItem).enchant(nullptr);
		}
		break;
	case 2:
		prizeItem = Generator::randomMissile((Dungeon::depth / 5) + 1);
		if (weaponOf(prizeItem).hasCurseEnchant()) {
			weaponOf(prizeItem).enchant(nullptr);
		}
		break;
	case 3:
	case 4:
		prizeItem = Generator::randomArmor((Dungeon::depth / 5) + 1);
		if (armorOf(prizeItem).hasCurseGlyph()) {
			armorOf(prizeItem).inscribe(nullptr);
		}
		break;
	}
	prizeItem->cursed = false;
	prizeItem->cursedKnown = true;

	// 33% chance for an extra update.
	if (Random::Int(3) == 0) {
		prizeItem->upgrade();
	}

	return prizeItem;
}

}  // namespace

// Java: @Override public int minWidth() { return 6; } (:41-44)
int PoolRoom::minWidth() const {
	return 6;
}

// Java: @Override public int minHeight() { return 6; } (:46-49)
int PoolRoom::minHeight() const {
	return 6;
}

// Java: public void paint(Level level ) (:51-100)
void PoolRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::WATER);

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: door.set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "PoolRoom::paint(): no entrance Door");
	}
	door->set(Door::Type::REGULAR);

	int x = -1;
	int y = -1;
	if (door->x == left) {
		x = right - 1;
		y = top + height() / 2;
		Painter::fill(level, left + 1, top + 1, 1, height() - 2,
		              Terrain::EMPTY_SP);
	} else if (door->x == right) {
		x = left + 1;
		y = top + height() / 2;
		Painter::fill(level, right - 1, top + 1, 1, height() - 2,
		              Terrain::EMPTY_SP);
	} else if (door->y == top) {
		x = left + width() / 2;
		y = bottom - 1;
		Painter::fill(level, left + 1, top + 1, width() - 2, 1,
		              Terrain::EMPTY_SP);
	} else if (door->y == bottom) {
		x = left + width() / 2;
		y = top + 1;
		Painter::fill(level, left + 1, bottom - 1, width() - 2, 1,
		              Terrain::EMPTY_SP);
	}

	int pos = x + y * level.width();
	// Java: level.drop( prize( level ), pos ).type = Heap.Type.CHEST;
	// TODO(Level::drop): not implemented at this commit (Item/Heap placement)
	// -- the chest drop aborts after the draws Java makes before it.
	spd::Ref<Heap> heap = level.drop(prize(level), pos);
	if (heap == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PoolRoom::paint(): Level::drop returned null");
	}
	heap->type = Heap::Type::CHEST;
	Painter::set(level, pos, Terrain::PEDESTAL);

	level.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfInvisibility>());

	for (int i = 0; i < NPIRANHAS; i++) {
		spd::Ref<actors::mobs::Piranha> piranha =
			actors::mobs::Piranha::random();
		do {
			piranha->pos = level.pointToCell(random());
		} while (mapAt(level, piranha->pos) != Terrain::WATER ||
		         level.findMob(piranha->pos) != nullptr);
		level.mobs.add(piranha);
	}
}

const char* PoolRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool PoolRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPoolRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom",
	PoolRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
