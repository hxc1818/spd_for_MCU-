// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SacrificeRoom
// (SPN v4.0.3). See SacrificeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SacrificeRoom.h"

#include <cstdlib>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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
using items::Item;

namespace {

// Java: Challenges.isItemBlocked(prize) tests `prize instanceof Dewdrop`;
// Dewdrop is not ported, so no item can match today (false is Java's answer
// for every other item).
bool itemBlocked(const spd::Ref<Item>& item) {
	return Challenges::isItemBlocked(item->isInstanceOf(
		"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop"));
}

// Java's checked `(Weapon) prize` uses, spelled with the -fno-rtti type test
// so a wrong type raises ClassCastException instead of undefined behaviour.
items::weapon::Weapon& weaponOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon")) {
		spd::throwJavaException("ClassCastException",
		                        "SacrificeRoom: prize is not a Weapon");
	}
	return static_cast<items::weapon::Weapon&>(*item);
}

}  // namespace

// Java: @Override public int minWidth() { return 7; } (:40-41)
int SacrificeRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:42)
int SacrificeRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:44-82)
void SacrificeRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::CHASM);

	Point c = center();
	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: door.x on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "SacrificeRoom::paint(): no entrance Door");
	}
	if (door->x == left || door->x == right) {
		if (door->y == c.y) {
			c.y += Random::Int(2) == 0 ? -1 : +1;
		}
		Point p = Painter::drawInside(level, *this, *door,
		                             std::abs(door->x - c.x) - 2,
		                             Terrain::EMPTY_SP);
		for (; p.y != c.y; p.y += p.y < c.y ? +1 : -1) {
			Painter::set(level, p, Terrain::EMPTY_SP);
		}
	} else {
		if (door->x == c.x) {
			c.x += Random::Int(2) == 0 ? -1 : +1;
		}
		Point p = Painter::drawInside(level, *this, *door,
		                             std::abs(door->y - c.y) - 2,
		                             Terrain::EMPTY_SP);
		for (; p.x != c.x; p.x += p.x < c.x ? +1 : -1) {
			Painter::set(level, p, Terrain::EMPTY_SP);
		}
	}

	// we add four statues to give some cover from ranged enemies
	Point statue(c);
	statue.x -= 2;
	if (statue.x > left) {
		Painter::set(level, statue, Terrain::STATUE);
	}
	statue.x += 2;
	statue.y -= 2;
	if (statue.y > top) {
		Painter::set(level, statue, Terrain::STATUE);
	}
	statue.y += 2;
	statue.x += 2;
	if (statue.x < right) {
		Painter::set(level, statue, Terrain::STATUE);
	}
	statue.x -= 2;
	statue.y += 2;
	if (statue.y < bottom) {
		Painter::set(level, statue, Terrain::STATUE);
	}

	Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::EMBERS);
	Painter::set(level, c, Terrain::PEDESTAL);

	// Java: Blob.seed( level.pointToCell(c), 6 + Dungeon.depth * 4,
	//       SacrificialFire.class, level ).setPrize(prize(level));
	spd::Ref<actors::blobs::Blob> fire = actors::blobs::Blob::seed(
		level.pointToCell(c), 6 + Dungeon::depth * 4,
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
			"SacrificialFire"),
		level);
	if (fire == nullptr) {
		// Blob.seed only returns null for an unregistered class; Java would
		// NPE at setPrize.
		spd::throwJavaException(
			"NullPointerException",
			"SacrificeRoom::paint(): Blob.seed returned null for "
			"SacrificialFire");
	}
	// Java's generic seed return is unchecked-cast to SacrificialFire; the
	// registry key above is exactly that class.
	static_cast<actors::blobs::SacrificialFire&>(*fire).setPrize(
		prize(level));

	door->set(Door::Type::EMPTY);
}

// Java: public static Item prize( Level level ) (:84-107)
spd::Ref<Item> SacrificeRoom::prize(Level& level) {
	(void)level;
	// 1 floor set higher than normal
	spd::Ref<Item> prizeItem =
		Generator::randomWeapon((Dungeon::depth / 5) + 1);

	if (itemBlocked(prizeItem)) {
		spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
		gold->random();
		return gold;
	}

	// always generate the curse to prevent parchment scrap from altering
	// levelgen
	spd::Ref<items::weapon::Weapon::Enchantment> curse =
		items::weapon::Weapon::Enchantment::randomCurse();

	// if it isn't already cursed, give it a free upgrade
	items::weapon::Weapon& weapon = weaponOf(prizeItem);
	if (!prizeItem->cursed) {
		prizeItem->upgrade();
		// curse the weapon, unless it has a glyph
		if (!weapon.hasGoodEnchant()) {
			weapon.enchant(curse);
		}
	}
	prizeItem->cursed = prizeItem->cursedKnown = true;

	return prizeItem;
}

const char* SacrificeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool SacrificeRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSacrificeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SacrificeRoom",
	SacrificeRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
