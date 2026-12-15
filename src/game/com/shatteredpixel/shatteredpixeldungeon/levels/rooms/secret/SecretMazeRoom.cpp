// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretMazeRoom
// (SPN v4.0.3). See SecretMazeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretMazeRoom.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

constexpr const char* kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
constexpr const char* kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

}  // namespace

// Java: @Override public int minWidth() (:41-44)
int SecretMazeRoom::minWidth() const {
	return 14;
}

// Java: @Override public int minHeight() (:46-49)
int SecretMazeRoom::minHeight() const {
	return 14;
}

// Java: @Override public int maxWidth() (:51-54)
int SecretMazeRoom::maxWidth() const {
	return 18;
}

// Java: @Override public int maxHeight() (:56-59)
int SecretMazeRoom::maxHeight() const {
	return 18;
}

// Java: @Override public void paint(Level level) (:61-125)
void SecretMazeRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	// TODO(Maze): not ported at this commit -- Java:
	//   Maze.allowDiagonals = false;
	//   boolean[][] maze = Maze.generate(this);
	//   boolean[] passable = new boolean[width()*height()];
	//   ... carve the WALL cells from the maze and record passable ...
	//   PathFinder.setMapSize(width(), height());
	//   Point entrance = entrance();
	//   int entrancePos = (entrance.x-left) + width()*(entrance.y-top);
	//   PathFinder.buildDistanceMap(entrancePos, passable);
	//   ... scan PathFinder.distance for the farthest reachable cell ...
	// Maze consumes its own RNG stream, so the layout and bestDistP cannot
	// be reproduced here.

	PathFinder::setMapSize(width(), height());

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretMazeRoom::paint(): no entrance Door connected");
	}

	// Java: Item prize; if (Random.Int(2) == 0) { prize =
	// Generator.randomWeapon((Dungeon.depth / 5) + 1, true);
	// if (((Weapon)prize).hasCurseEnchant()) ((Weapon)prize).enchant(null);
	// } else { prize = Generator.randomArmor((Dungeon.depth / 5) + 1);
	// if (((Armor)prize).hasCurseGlyph()) ((Armor)prize).inscribe(null); }
	spd::Ref<items::Item> prize;
	if (Random::Int(2) == 0) {
		prize = items::Generator::randomWeapon(Dungeon::depth / 5 + 1, true);
		if (prize == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SecretMazeRoom::paint(): Generator returned null");
		}
		// Java's (Weapon) cast: the -fno-rtti check then the downcast.
		if (!prize->isInstanceOf(kWeaponName)) {
			spd::throwJavaException(
				"ClassCastException",
				"SecretMazeRoom::paint(): %s is not a Weapon",
				prize->javaClassName());
		}
		const spd::Ref<items::weapon::Weapon> weapon =
			std::static_pointer_cast<items::weapon::Weapon>(prize);
		if (weapon->hasCurseEnchant()) {
			weapon->enchant(nullptr);
		}
	} else {
		prize = items::Generator::randomArmor(Dungeon::depth / 5 + 1);
		if (prize == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SecretMazeRoom::paint(): Generator returned null");
		}
		// Java's (Armor) cast: the -fno-rtti check then the downcast.
		if (!prize->isInstanceOf(kArmorName)) {
			spd::throwJavaException(
				"ClassCastException",
				"SecretMazeRoom::paint(): %s is not an Armor",
				prize->javaClassName());
		}
		const spd::Ref<items::armor::Armor> armor =
			std::static_pointer_cast<items::armor::Armor>(prize);
		if (armor->hasCurseGlyph()) {
			armor->inscribe(nullptr);
		}
	}
	prize->cursed = false;
	prize->cursedKnown = true;

	// 33% chance for an extra upgrade.
	if (Random::Int(3) == 0) {
		prize->upgrade();
	}

	// TODO(Maze): level.drop(prize, level.pointToCell(bestDistP)).type =
	//   Heap.Type.CHEST; -- bestDistP comes from the maze distance map above.

	PathFinder::setMapSize(level.width(), level.height());

	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretMazeRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretMazeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretMazeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretMazeRoom",
	SecretMazeRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
