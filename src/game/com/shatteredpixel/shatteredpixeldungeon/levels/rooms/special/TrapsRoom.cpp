// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom
// (SPN v4.0.3). See TrapsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TrapsRoom.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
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
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Heap;
using items::Item;
using traps::Trap;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "TrapsRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: private static Class<? extends Trap>[][] levelTraps (:160-171), one
// row per region. The classes are dotted names resolved through the save
// registry on use (see the header note).
const std::array<std::vector<const char*>, 5>& levelTrapNames() {
	static const std::array<std::vector<const char*>, 5> kNames = {{
		// sewers
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "TeleportationTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlockTrap"},
		// prison
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "PoisonDartTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap"},
		// caves
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "PoisonDartTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap"},
		// city
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WarpingTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "DisintegrationTrap"},
		// halls, muahahahaha
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap"},
	}};
	return kNames;
}

// Java: Level::setTrap(Trap trap, int pos) is not ported at this commit. Its
// whole body (Level.java:1091-1099) is traps.remove + trap.set + traps.put +
// GameScene.updateMap, all reachable through Level's public members, so it is
// reproduced here instead of silently dropping the trap from the level.
void setTrapAt(Level& level, const spd::Ref<Trap>& trap, int pos) {
	spd::Ref<Trap> existingTrap = level.traps.get(pos);
	if (existingTrap != nullptr) {
		level.traps.remove(pos);
	}
	trap->set(pos);
	level.traps.put(pos, trap);
	scenes::GameScene::updateMap(pos);
}

// Java's checked `(Weapon) prize` cast, with the -fno-rtti type test so a
// wrong type raises ClassCastException instead of undefined behaviour.
items::weapon::Weapon& weaponOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon")) {
		spd::throwJavaException("ClassCastException",
		                        "TrapsRoom: prize is not a Weapon");
	}
	return static_cast<items::weapon::Weapon&>(*item);
}

// Java's checked `(Armor) prize` cast.
items::armor::Armor& armorOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor")) {
		spd::throwJavaException("ClassCastException",
		                        "TrapsRoom: prize is not an Armor");
	}
	return static_cast<items::armor::Armor&>(*item);
}

// Java: private static Item prize( Level level ) (:125-157)
spd::Ref<Item> prize(Level& level) {
	spd::Ref<Item> prizeItem;

	// 67% chance for prize item
	if (Random::Int(3) != 0) {
		prizeItem = level.findPrizeItem();
		if (prizeItem != nullptr) {
			return prizeItem;
		}
	}

	// 1 floor set higher in probability, never cursed
	if (Random::Int(2) == 0) {
		prizeItem = Generator::randomWeapon((Dungeon::depth / 5) + 1);
		items::weapon::Weapon& weapon = weaponOf(prizeItem);
		if (weapon.hasCurseEnchant()) {
			weapon.enchant(nullptr);
		}
	} else {
		prizeItem = Generator::randomArmor((Dungeon::depth / 5) + 1);
		items::armor::Armor& armor = armorOf(prizeItem);
		if (armor.hasCurseGlyph()) {
			armor.inscribe(nullptr);
		}
	}
	prizeItem->cursed = false;
	prizeItem->cursedKnown = true;

	// 33% chance for an extra update.
	if (Random::Int(3) == 0) {
		prizeItem->upgrade();
	}

	return prizeItem;
}

// Java: level.drop( item, pos ).type = Heap.Type.CHEST;
// TODO(Level::drop): not implemented at this commit (Item/Heap placement) --
// the chest drop aborts after the draws Java makes before it.
void dropAsChest(Level& level, spd::Ref<Item> item, int pos) {
	spd::Ref<Heap> heap = level.drop(item, pos);
	if (heap == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TrapsRoom::paint(): Level::drop returned null");
	}
	heap->type = Heap::Type::CHEST;
}

}  // namespace

// Java: @Override public int minWidth() { return 6; } (:51-52) -- size is a
// bit limited to prevent too many or too few traps.
int TrapsRoom::minWidth() const {
	return 6;
}

// Java: public int maxWidth() { return 8; } (:53)
int TrapsRoom::maxWidth() const {
	return 8;
}

// Java: @Override public int minHeight() { return 6; } (:55-56)
int TrapsRoom::minHeight() const {
	return 6;
}

// Java: public int maxHeight() { return 8; } (:57)
int TrapsRoom::maxHeight() const {
	return 8;
}

// Java: public void paint( Level level ) (:59-123)
void TrapsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Class* trapClass = nullptr;
	switch (Random::Int(4)) {
	case 0:
		trapClass = nullptr;
		break;
	default: {
		const int region = Dungeon::depth / 5;
		if (region < 0 ||
		    region >= static_cast<int>(levelTrapNames().size())) {
			// Java: levelTraps[Dungeon.depth/5] -- AIOOBE.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"TrapsRoom::paint(): region %d, table %d", region,
				static_cast<int>(levelTrapNames().size()));
		}
		// Random.oneOf draws exactly one Int(3) (or Int(1) in the halls).
		std::vector<const char*> row = levelTrapNames()[static_cast<size_t>(region)];
		trapClass = spd::findClass(Random::oneOf(row.data(), row.size()));
		break;
	}
	}

	if (trapClass == nullptr) {
		Painter::fill(level, *this, 1, Terrain::CHASM);
	} else {
		Painter::fill(level, *this, 1, Terrain::TRAP);
	}

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: door.set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "TrapsRoom::paint(): no entrance Door");
	}
	door->set(Door::Type::REGULAR);

	int lastRow =
		mapAt(level, left + 1 + (top + 1) * level.width()) == Terrain::CHASM
			? Terrain::CHASM
			: Terrain::EMPTY;

	int x = -1;
	int y = -1;
	if (door->x == left) {
		x = right - 1;
		y = top + height() / 2;
		Painter::fill(level, x, top + 1, 1, height() - 2, lastRow);
	} else if (door->x == right) {
		x = left + 1;
		y = top + height() / 2;
		Painter::fill(level, x, top + 1, 1, height() - 2, lastRow);
	} else if (door->y == top) {
		x = left + width() / 2;
		y = bottom - 1;
		Painter::fill(level, left + 1, y, width() - 2, 1, lastRow);
	} else if (door->y == bottom) {
		x = left + width() / 2;
		y = top + 1;
		Painter::fill(level, left + 1, y, width() - 2, 1, lastRow);
	}

	for (const Point& p : getPoints()) {
		int cell = level.pointToCell(p);
		if (mapAt(level, cell) == Terrain::TRAP) {
			// Java: level.setTrap(Reflection.newInstance(trapClass).reveal(),
			//       cell);
			// TODO(Level::setTrap): not ported at this commit -- setTrapAt()
			// above reproduces its Java body from public members.
			spd::Bundlable* raw = spd::newInstance(trapClass->name);
			if (raw == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"TrapsRoom::paint(): Reflection.newInstance returned null");
			}
			spd::Ref<Trap> trap(static_cast<Trap*>(raw));
			trap->reveal();
			setTrapAt(level, trap, cell);
		}
	}

	int pos = x + y * level.width();
	if (Random::Int(3) == 0) {
		if (lastRow == Terrain::CHASM) {
			Painter::set(level, pos, Terrain::EMPTY);
		}
		dropAsChest(level, prize(level), pos);
	} else {
		Painter::set(level, pos, Terrain::PEDESTAL);
		dropAsChest(level, prize(level), pos);
	}

	level.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfLevitation>());
}

const char* TrapsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool TrapsRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTrapsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom",
	TrapsRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
