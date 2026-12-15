// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CryptRoom
// (SPN v4.0.3). See CryptRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CryptRoom.h"

#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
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

using painters::Painter;

using items::Generator;
using items::Item;

namespace {

const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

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

}  // namespace

// Java: public void paint( Level level ) (:39-72)
void CryptRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Point c = center();
	int cx = c.x;
	int cy = c.y;

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "CryptRoom::paint");

	entrance->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));

	if (entrance->x == left) {
		Painter::set(level, Point(right - 1, top + 1), Terrain::STATUE);
		Painter::set(level, Point(right - 1, bottom - 1), Terrain::STATUE);
		cx = right - 2;
	} else if (entrance->x == right) {
		Painter::set(level, Point(left + 1, top + 1), Terrain::STATUE);
		Painter::set(level, Point(left + 1, bottom - 1), Terrain::STATUE);
		cx = left + 2;
	} else if (entrance->y == top) {
		Painter::set(level, Point(left + 1, bottom - 1), Terrain::STATUE);
		Painter::set(level, Point(right - 1, bottom - 1), Terrain::STATUE);
		cy = bottom - 2;
	} else if (entrance->y == bottom) {
		Painter::set(level, Point(left + 1, top + 1), Terrain::STATUE);
		Painter::set(level, Point(right - 1, top + 1), Terrain::STATUE);
		cy = top + 2;
	}

	// Java: level.drop( prize( level ), cx + cy * level.width() ).type =
	//       Heap.Type.TOMB;
	const spd::Ref<items::Heap> heap =
		level.drop(prize(level), cx + cy * level.width());
	if (heap == nullptr) {
		// Java dereferences the result of drop() directly.
		spd::throwJavaException(
			"NullPointerException",
			"CryptRoom::paint: Level::drop returned null");
	}
	heap->type = items::Heap::Type::TOMB;
}

// Java: private static Item prize( Level level ) (:74-97)
spd::Ref<Item> CryptRoom::prize(Level& level) {
	(void)level;

	// Java: Armor prize = Generator.randomArmor( (Dungeon.depth / 5) + 1);
	const spd::Ref<Item> rolled = Generator::randomArmor((Dungeon::depth / 5) + 1);
	if (rolled == nullptr || !rolled->isInstanceOf(kArmorName)) {
		// Java's (Armor) cast would throw ClassCastException.
		spd::throwJavaException(
			"ClassCastException",
			"CryptRoom::prize: Generator.randomArmor returned %s",
			rolled == nullptr ? "null" : rolled->javaClassName());
	}
	const spd::Ref<items::armor::Armor> prize =
		std::static_pointer_cast<items::armor::Armor>(rolled);

	// Java: if (Challenges.isItemBlocked(prize)) return new Gold().random();
	// The port's isItemBlocked takes the `item instanceof Dewdrop` answer;
	// an Armor never is one, so false is exact here.
	if (Challenges::isItemBlocked(false)) {
		const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
		// Gold::random() always returns *this (Gold.cpp), so the Ref owns it.
		(void)gold->random();
		return gold;
	}

	// always generate the curse to prevent parchment scrap from altering
	// levelgen
	// Java: Armor.Glyph curse = Armor.Glyph.randomCurse();
	const spd::Ref<items::armor::Armor::Glyph> curse =
		items::armor::Armor::Glyph::randomCurse();

	// if it isn't already cursed, give it a free upgrade
	if (!prize->cursed) {
		prize->upgrade();
		// curse the armor, unless it has a glyph
		if (!prize->hasGoodGlyph()) {
			prize->inscribe(curse);
		}
	}
	prize->cursed = prize->cursedKnown = true;

	return prize;
}

bool CryptRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* CryptRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CryptRoom",
	CryptRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
