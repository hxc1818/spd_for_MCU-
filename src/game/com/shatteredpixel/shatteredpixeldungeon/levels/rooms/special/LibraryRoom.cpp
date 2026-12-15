// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LibraryRoom
// (SPN v4.0.3). See LibraryRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LibraryRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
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

using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Item;

namespace {

const char* const kTrinketCatalyst =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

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
		                        "LibraryRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: public void paint( Level level ) (:39-66)
void LibraryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "LibraryRoom::paint");

	Painter::fill(level, left + 1, top + 1, width() - 2, 1,
	              Terrain::BOOKSHELF);
	Painter::drawInside(level, *this, *entrance, 1, Terrain::EMPTY_SP);

	const int n = Random::NormalIntRange(1, 3);
	for (int i = 0; i < n; i++) {
		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
		         level.heaps.get(pos) != nullptr);
		spd::Ref<Item> item;
		if (i == 0) {
			// Java evaluates the draw before the chosen constructor.
			item = Random::Int(2) == 0
			           ? spd::Ref<Item>(spd::makeRef<items::scrolls::ScrollOfIdentify>())
			           : spd::Ref<Item>(spd::makeRef<items::scrolls::ScrollOfRemoveCurse>());
		} else {
			item = prize(level);
		}
		level.drop(item, pos);
	}

	entrance->set(Door::Type::LOCKED);

	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

// Java: private static Item prize( Level level ) (:68-79)
spd::Ref<Item> LibraryRoom::prize(Level& level) {
	// Java: Item prize = level.findPrizeItem(TrinketCatalyst.class);
	spd::Ref<Item> prize;
	const spd::Class* const catalystClass = spd::findClass(kTrinketCatalyst);
	if (catalystClass == nullptr) {
		// TODO(TrinketCatalyst): no registry entry, so Java's class literal
		// cannot be named; nothing can be a catalyst prize either.
	} else {
		prize = level.findPrizeItem(catalystClass);
	}
	if (prize == nullptr) {
		// Java: prize = level.findPrizeItem(Scroll.class);
		const spd::Class* const scrollClass = spd::findClass(kScroll);
		if (scrollClass == nullptr) {
			// TODO(Scroll): the class is ported and registered; this is a
			// wiring guard only.
			spd::throwJavaException(
				"NullPointerException",
				"LibraryRoom::prize: class %s is not in the save registry",
				kScroll);
		}
		prize = level.findPrizeItem(scrollClass);
		if (prize == nullptr) {
			// Java: prize = Generator.random( Generator.Category.SCROLL );
			prize = Generator::random(Generator::Category::SCROLL);
		}
	}

	return prize;
}

bool LibraryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* LibraryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"LibraryRoom",
	LibraryRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
