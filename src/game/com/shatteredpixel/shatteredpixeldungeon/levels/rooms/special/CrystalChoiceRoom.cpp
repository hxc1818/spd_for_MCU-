// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalChoiceRoom
// (SPN v4.0.3). See CrystalChoiceRoom.h for the scope and representation
// notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalChoiceRoom.h"

#include <cstring>
#include <utility>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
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

// Java: room.square() -- Rect.square() dispatches to Room's OVERRIDDEN
// inclusive width()/height(). The ported Rect methods are non-virtual, so the
// inclusive product is written out explicitly.
int roomSquare(const Room& room) {
	return room.width() * room.height();
}

}  // namespace

// Java: @Override public int minWidth() { return 7; } (:40-41)
int CrystalChoiceRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:42)
int CrystalChoiceRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:44-137)
void CrystalChoiceRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "CrystalChoiceRoom::paint");

	// Java: Room entry = new EmptyRoom(); Room room1/room2 = new EmptyRoom();
	// Each constructor consumes StandardRoom's one size-category draw, in
	// Java's declaration order.
	standard::EmptyRoom entry;
	standard::EmptyRoom room1Object;
	standard::EmptyRoom room2Object;
	standard::EmptyRoom* room1 = &room1Object;
	standard::EmptyRoom* room2 = &room2Object;

	if (entrance->x == left) {
		entry.set(left + 1, top + 1, left + 2, bottom - 1);

		const int centerY = center().y;
		room1->set(entry.right + 2, top + 1, right - 1, centerY - 1);
		room2->set(entry.right + 2, room1->bottom + 2, right - 1, bottom - 1);

		Painter::set(level,
		             Point(entry.right + 1, (room1->top + room1->bottom + 1) / 2),
		             Terrain::CRYSTAL_DOOR);
		Painter::set(level,
		             Point(entry.right + 1, (room2->top + room2->bottom) / 2),
		             Terrain::CRYSTAL_DOOR);

	} else if (entrance->y == top) {
		entry.set(left + 1, top + 1, right - 1, top + 2);

		const int centerX = center().x;
		room1->set(left + 1, entry.bottom + 2, centerX - 1, bottom - 1);
		room2->set(room1->right + 2, entry.bottom + 2, right - 1, bottom - 1);

		Painter::set(level,
		             Point((room1->left + room1->right + 1) / 2,
		                   entry.bottom + 1),
		             Terrain::CRYSTAL_DOOR);
		Painter::set(level,
		             Point((room2->left + room2->right) / 2,
		                   entry.bottom + 1),
		             Terrain::CRYSTAL_DOOR);

	} else if (entrance->x == right) {
		entry.set(right - 2, top + 1, right - 1, bottom - 1);
		Painter::drawLine(level, Point(right - 1, top + 1),
		                  Point(right - 1, bottom - 1), Terrain::EMPTY);

		const int centerY = center().y;
		room1->set(left + 1, top + 1, entry.left - 2, centerY - 1);
		room2->set(left + 1, room1->bottom + 2, entry.left - 2, bottom - 1);

		Painter::set(level,
		             Point(entry.left - 1, (room1->top + room1->bottom + 1) / 2),
		             Terrain::CRYSTAL_DOOR);
		Painter::set(level,
		             Point(entry.left - 1, (room2->top + room2->bottom) / 2),
		             Terrain::CRYSTAL_DOOR);

	} else if (entrance->y == bottom) {
		entry.set(left + 1, bottom - 2, right - 1, bottom - 1);

		const int centerX = center().x;
		room1->set(left + 1, top + 1, centerX - 1, entry.top - 2);
		room2->set(room1->right + 2, top + 1, right - 1, entry.top - 2);

		Painter::set(level,
		             Point((room1->left + room1->right + 1) / 2,
		                   entry.top - 1),
		             Terrain::CRYSTAL_DOOR);
		Painter::set(level,
		             Point((room2->left + room2->right) / 2, entry.top - 1),
		             Terrain::CRYSTAL_DOOR);
	}

	Painter::fill(level, entry, Terrain::EMPTY);
	Painter::fill(level, *room1, Terrain::EMPTY_SP);
	Painter::fill(level, *room2, Terrain::EMPTY_SP);

	if (Random::Int(2) == 0) {
		std::swap(room1, room2);
	}

	const int n = Random::NormalIntRange(3, 4);
	for (int i = 0; i < n; i++) {
		// Java: Generator.random(Random.oneOf(POTION, SCROLL));
		Generator::Category cats[2] = {Generator::Category::POTION,
		                              Generator::Category::SCROLL};
		const Generator::Category cat = Random::oneOf(cats, 2);
		const spd::Ref<Item> reward = Generator::random(cat);
		int pos;
		do {
			if (roomSquare(*room1) >= 16) {
				pos = level.pointToCell(room1->random(1));
			} else {
				pos = level.pointToCell(room1->random(0));
			}
		} while (level.heaps.get(pos) != nullptr);
		level.drop(reward, pos);
	}

	// Java: Item hidden = Generator.random(Random.oneOf(WAND, RING,
	// ARTIFACT));
	Generator::Category hiddenCats[3] = {Generator::Category::WAND,
	                                     Generator::Category::RING,
	                                     Generator::Category::ARTIFACT};
	const spd::Ref<Item> hidden =
		Generator::random(Random::oneOf(hiddenCats, 3));
	const spd::Ref<items::Heap> chest =
		level.drop(hidden, level.pointToCell(room2->center()));
	if (chest == nullptr) {
		// Java dereferences the result of drop() directly.
		spd::throwJavaException(
			"NullPointerException",
			"CrystalChoiceRoom::paint: Level::drop returned null");
	}
	chest->type = items::Heap::Type::CHEST;
	// opening the chest is optional, so it doesn't count for exploration
	// bonus
	chest->autoExplored = true;

	level.addItemToSpawn(spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));

	entrance->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

bool CrystalChoiceRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* CrystalChoiceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalChoiceRoom",
	CrystalChoiceRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
