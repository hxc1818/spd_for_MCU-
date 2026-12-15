// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LaboratoryRoom
// (SPN v4.0.3). See LaboratoryRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LaboratoryRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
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

const char* const kAlchemyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy";
const char* const kTrinketCatalyst =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";
const char* const kPotionOfStrength =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";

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
		                        "LaboratoryRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: public void paint( Level level ) (:46-123)
void LaboratoryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "LaboratoryRoom::paint");

	Point pot;
	bool hasPot = false;
	if (entrance->x == left) {
		pot.set(right - 1, Random::Int(2) == 0 ? top + 1 : bottom - 1);
		hasPot = true;
	} else if (entrance->x == right) {
		pot.set(left + 1, Random::Int(2) == 0 ? top + 1 : bottom - 1);
		hasPot = true;
	} else if (entrance->y == top) {
		pot.set(Random::Int(2) == 0 ? left + 1 : right - 1, bottom - 1);
		hasPot = true;
	} else if (entrance->y == bottom) {
		pot.set(Random::Int(2) == 0 ? left + 1 : right - 1, top + 1);
		hasPot = true;
	}
	if (!hasPot) {
		// Java passes the null Point to Painter.set, which NPEs on p.x.
		spd::throwJavaException(
			"NullPointerException",
			"LaboratoryRoom::paint: entrance is not on an edge");
	}
	Painter::set(level, pot, Terrain::ALCHEMY);

	const int chapter = 1 + Dungeon::depth / 5;
	// Java: Blob.seed( pot.x + level.width() * pot.y, 1, Alchemy.class,
	//       level );
	const spd::Class* const alchemyClass = spd::findClass(kAlchemyName);
	if (alchemyClass == nullptr) {
		// Registry stub is always present at this commit; guard for a future
		// regeneration without the class.
		spd::throwJavaException(
			"NullPointerException",
			"LaboratoryRoom::paint: class %s is not in the save registry",
			kAlchemyName);
	}
	// TODO(Alchemy): the blob is not ported, so creating it goes through the
	// registry's unportedClass() stub and refuses loudly.
	actors::blobs::Blob::seed(pot.x + level.width() * pot.y, 1, alchemyClass,
	                          level);

	int pos;
	do {
		pos = level.pointToCell(random());
	} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
	         level.heaps.get(pos) != nullptr);
	// TODO(EnergyCrystal): not ported at this commit. Java:
	//   level.drop(new EnergyCrystal().quantity(5), pos);
	// The placement draw above is preserved; the drop is skipped.
	(void)pos;

	const int n = Random::NormalIntRange(1, 2);
	for (int i = 0; i < n; i++) {
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
		         level.heaps.get(pos) != nullptr);
		level.drop(prize(level), pos);
	}

	// guide pages
	// Java: Collection<String> allPages = Document.ALCHEMY_GUIDE.pageNames();
	//       ... missingPages ...
	//       int chapterTarget = missingPages.size() <= 5 ? 2 : 1;
	//       if (!missingPages.isEmpty() && chapter >= chapterTarget) {
	//           int pagesToDrop = Math.min(missingPages.size(),
	//                                      (chapter - chapterTarget) + 1);
	//           for (...) { AlchemyPage p = new AlchemyPage();
	//                       p.page(missingPages.remove(0));
	//                       do { pos = level.pointToCell(random()); }
	//                       while (map[pos] != EMPTY_SP || heaps.get(pos) != null);
	//                       level.drop(p, pos); }
	//       }
	// TODO(Document): journal.Document is not ported, so the missing-page
	// count -- and therefore how many placement draws Java consumes --
	// cannot be reproduced. chapter is kept above because Java computes it
	// before this block.
	(void)chapter;

	entrance->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

// Java: private static Item prize( Level level ) (:125-136)
spd::Ref<Item> LaboratoryRoom::prize(Level& level) {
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
		// Java: prize = level.findPrizeItem(PotionOfStrength.class);
		const spd::Class* const strengthClass = spd::findClass(kPotionOfStrength);
		if (strengthClass == nullptr) {
			// PotionOfStrength IS ported and registered; wiring guard only.
			spd::throwJavaException(
				"NullPointerException",
				"LaboratoryRoom::prize: class %s is not in the save registry",
				kPotionOfStrength);
		}
		prize = level.findPrizeItem(strengthClass);
		if (prize == nullptr) {
			// Java: prize = Generator.random(Random.oneOf(POTION, STONE));
			Generator::Category cats[2] = {Generator::Category::POTION,
			                               Generator::Category::STONE};
			prize = Generator::random(Random::oneOf(cats, 2));
		}
	}

	return prize;
}

bool LaboratoryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* LaboratoryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"LaboratoryRoom",
	LaboratoryRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
