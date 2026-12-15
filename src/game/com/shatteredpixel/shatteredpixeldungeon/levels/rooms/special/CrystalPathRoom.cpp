// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalPathRoom
// (SPN v4.0.3). See CrystalPathRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalPathRoom.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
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

const char* const kExoticPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"ExoticPotion";
const char* const kExoticScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ExoticScroll";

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

const spd::Class* classOrThrow(const std::string& javaName,
                              const char* where) {
	const spd::Class* const cls = spd::findClass(javaName.c_str());
	if (cls == nullptr) {
		// Java passes a null Class to undoDrop here, which NPEs.
		spd::throwJavaException("NullPointerException",
		                        "%s: no registry entry for '%s'", where,
		                        javaName.c_str());
	}
	return cls;
}

// Java's `a instanceof ExoticPotion ? ExoticPotion.exoToReg.get(aCls) : aCls`.
// The returned name may point into `storage`, which must outlive it.
const char* regularClassNameFor(const spd::Ref<Item>& item,
                                std::string& storage) {
	const char* cls = item->javaClassName();
	if (item->isInstanceOf(kExoticPotion)) {
		storage = items::potions::exotic::ExoticPotion::exoToReg().get(cls);
		return storage.c_str();
	}
	if (item->isInstanceOf(kExoticScroll)) {
		storage = items::scrolls::exotic::ExoticScroll::exoToReg().get(cls);
		return storage.c_str();
	}
	return cls;
}

}  // namespace

// Java: @Override public int minWidth() { return 7; } (:48-49)
int CrystalPathRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:50)
int CrystalPathRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:52-252)
void CrystalPathRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	// rooms are ordered from closest to furthest from the entrance
	// Java: EmptyRoom[] rooms = new EmptyRoom[6]; each constructor draws.
	std::array<standard::EmptyRoom, 6> rooms;

	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "CrystalPathRoom::paint");
	// Java: Point entry = new Point(entrance());
	const Point entry(entrance->x, entrance->y);

	int prize1 = 0;
	int prize2 = 0;
	if (entry.x == left || entry.x == right) {
		Painter::drawInside(level, *this, entry, width() > 8 ? 5 : 3,
		                    Terrain::EMPTY);

		const int roomW1 = width() >= 9 ? 2 : 1;
		const int roomW2 = width() % 2 == 0 ? 2 : 1;
		const int roomH = height() >= 9 ? 2 : 1;

		if (entry.x == left) {
			rooms[0].setPos(left + 1, entry.y - roomH - 1).resize(roomW1 - 1,
			                                                      roomH - 1);
			Painter::set(level, rooms[0].left, rooms[0].bottom + 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[1].setPos(left + 1, entry.y + 2).resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[1].left, rooms[1].top - 1,
			             Terrain::CRYSTAL_DOOR);

			rooms[2].setPos(rooms[1].right + 2, entry.y - roomH - 1)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[2].left, rooms[2].bottom + 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[3].setPos(rooms[1].right + 2, entry.y + 2)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[3].left, rooms[3].top - 1,
			             Terrain::CRYSTAL_DOOR);

			rooms[4].setPos(rooms[3].right + 2, entry.y - roomH - 1)
				.resize(roomW2 - 1, roomH);
			Painter::set(level, rooms[4].left - 1, rooms[4].bottom - 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[5].setPos(rooms[3].right + 2, entry.y + 1)
				.resize(roomW2 - 1, roomH);
			Painter::set(level, rooms[5].left - 1, rooms[5].top + 1,
			             Terrain::CRYSTAL_DOOR);

			prize1 = level.pointToCell(Point(rooms[4].left, rooms[4].bottom));
			prize2 = level.pointToCell(Point(rooms[5].left, rooms[5].top));
		} else {
			rooms[0].setPos(right - roomW1, entry.y - roomH - 1)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[0].right, rooms[0].bottom + 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[1].setPos(right - roomW1, entry.y + 2)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[1].right, rooms[1].top - 1,
			             Terrain::CRYSTAL_DOOR);

			rooms[2].setPos(rooms[1].left - roomW1 - 1, entry.y - roomH - 1)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[2].right, rooms[2].bottom + 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[3].setPos(rooms[1].left - roomW1 - 1, entry.y + 2)
				.resize(roomW1 - 1, roomH - 1);
			Painter::set(level, rooms[3].right, rooms[3].top - 1,
			             Terrain::CRYSTAL_DOOR);

			rooms[4].setPos(rooms[3].left - roomW2 - 1, entry.y - roomH - 1)
				.resize(roomW2 - 1, roomH);
			Painter::set(level, rooms[4].right + 1, rooms[4].bottom - 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[5].setPos(rooms[3].left - roomW2 - 1, entry.y + 1)
				.resize(roomW2 - 1, roomH);
			Painter::set(level, rooms[5].right + 1, rooms[5].top + 1,
			             Terrain::CRYSTAL_DOOR);

			prize1 = level.pointToCell(Point(rooms[4].right, rooms[4].bottom));
			prize2 = level.pointToCell(Point(rooms[5].right, rooms[5].top));
		}

	} else {
		Painter::drawInside(level, *this, entry, height() > 8 ? 5 : 3,
		                    Terrain::EMPTY);

		const int roomW = width() >= 9 ? 2 : 1;
		const int roomH1 = height() >= 9 ? 2 : 1;
		const int roomH2 = height() % 2 == 0 ? 2 : 1;

		if (entry.y == top) {
			rooms[0].setPos(entry.x - roomW - 1, top + 1)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[0].right + 1, rooms[0].top,
			             Terrain::CRYSTAL_DOOR);
			rooms[1].setPos(entry.x + 2, top + 1).resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[1].left - 1, rooms[1].top,
			             Terrain::CRYSTAL_DOOR);

			rooms[2].setPos(entry.x - roomW - 1, rooms[1].bottom + 2)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[2].right + 1, rooms[2].top,
			             Terrain::CRYSTAL_DOOR);
			rooms[3].setPos(entry.x + 2, rooms[1].bottom + 2)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[3].left - 1, rooms[3].top,
			             Terrain::CRYSTAL_DOOR);

			rooms[4].setPos(entry.x - roomW - 1, rooms[3].bottom + 2)
				.resize(roomW, roomH2 - 1);
			Painter::set(level, rooms[4].right - 1, rooms[4].top - 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[5].setPos(entry.x + 1, rooms[3].bottom + 2)
				.resize(roomW, roomH2 - 1);
			Painter::set(level, rooms[5].left + 1, rooms[5].top - 1,
			             Terrain::CRYSTAL_DOOR);

			prize1 = level.pointToCell(Point(rooms[4].right, rooms[4].top));
			prize2 = level.pointToCell(Point(rooms[5].left, rooms[5].top));
		} else {
			rooms[0].setPos(entry.x - roomW - 1, bottom - roomH1)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[0].right + 1, rooms[0].bottom,
			             Terrain::CRYSTAL_DOOR);
			rooms[1].setPos(entry.x + 2, bottom - roomH1)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[1].left - 1, rooms[1].bottom,
			             Terrain::CRYSTAL_DOOR);

			rooms[2].setPos(entry.x - roomW - 1, rooms[1].top - roomH1 - 1)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[2].right + 1, rooms[2].bottom,
			             Terrain::CRYSTAL_DOOR);
			rooms[3].setPos(entry.x + 2, rooms[1].top - roomH1 - 1)
				.resize(roomW - 1, roomH1 - 1);
			Painter::set(level, rooms[3].left - 1, rooms[3].bottom,
			             Terrain::CRYSTAL_DOOR);

			rooms[4].setPos(entry.x - roomW - 1, rooms[3].top - roomH2 - 1)
				.resize(roomW, roomH2 - 1);
			Painter::set(level, rooms[4].right - 1, rooms[4].bottom + 1,
			             Terrain::CRYSTAL_DOOR);
			rooms[5].setPos(entry.x + 1, rooms[3].top - roomH2 - 1)
				.resize(roomW, roomH2 - 1);
			Painter::set(level, rooms[5].left + 1, rooms[5].bottom + 1,
			             Terrain::CRYSTAL_DOOR);

			prize1 = level.pointToCell(Point(rooms[4].right, rooms[4].bottom));
			prize2 = level.pointToCell(Point(rooms[5].left, rooms[5].bottom));
		}
	}

	for (standard::EmptyRoom& room : rooms) {
		Painter::fill(level, room, Terrain::EMPTY_SP);
	}
	Painter::set(level, prize1, Terrain::PEDESTAL);
	Painter::set(level, prize2, Terrain::PEDESTAL);

	// random potion/scroll in rooms 1-4, with lower value ones going into
	// earlier rooms
	spd::ArrayList<spd::Ref<Item>> potions;
	spd::ArrayList<spd::Ref<Item>> scrolls;

	spd::ArrayList<spd::Ref<Item>> duplicates;

	if (Random::Int(2) == 0) {
		addRewardItem(Generator::Category::POTION, potions, duplicates);
		// Java: scrolls.add(Random.Float() < ExoticCrystals
		//       .consumableExoticChance() ? new ScrollOfMetamorphosis()
		//       : new ScrollOfTransmutation());
		// TODO(ExoticCrystals): unported trinket. Without it equipped Java's
		// chance is 0f (level -1), the only representable state; the draw is
		// preserved.
		const float exoticRoll = Random::Float();
		if (exoticRoll < 0.0f) {
			scrolls.add(spd::Ref<Item>(
				spd::makeRef<items::scrolls::exotic::ScrollOfMetamorphosis>()));
		} else {
			scrolls.add(spd::Ref<Item>(
				spd::makeRef<items::scrolls::ScrollOfTransmutation>()));
		}
	} else {
		// TODO(ExoticCrystals): same neutral chance (0f), draw preserved.
		const float exoticRoll = Random::Float();
		if (exoticRoll < 0.0f) {
			potions.add(spd::Ref<Item>(
				spd::makeRef<items::potions::exotic::PotionOfDivineInspiration>()));
		} else {
			potions.add(spd::Ref<Item>(
				spd::makeRef<items::potions::PotionOfExperience>()));
		}
		addRewardItem(Generator::Category::SCROLL, scrolls, duplicates);
	}
	addRewardItem(Generator::Category::POTION, potions, duplicates);
	addRewardItem(Generator::Category::SCROLL, scrolls, duplicates);
	addRewardItem(Generator::Category::POTION, potions, duplicates);
	addRewardItem(Generator::Category::SCROLL, scrolls, duplicates);

	// need to undo the changes to spawn chances that the duplicates created
	for (const spd::Ref<Item>& i : duplicates) {
		if (i->isInstanceOf(kExoticPotion)) {
			// Java: Generator.undoDrop(ExoticPotion.exoToReg.get(i.getClass()));
			const std::string regular =
				items::potions::exotic::ExoticPotion::exoToReg().get(
					i->javaClassName());
			Generator::undoDrop(classOrThrow(regular, "CrystalPathRoom"));
		} else if (i->isInstanceOf(kExoticScroll)) {
			const std::string regular =
				items::scrolls::exotic::ExoticScroll::exoToReg().get(
					i->javaClassName());
			Generator::undoDrop(classOrThrow(regular, "CrystalPathRoom"));
		} else {
			// Java: Generator.undoDrop(i);
			Generator::undoDrop(*i);
		}
	}

	// rarer potions/scrolls go later in the order
	potions.sort([&](const spd::Ref<Item>& a, const spd::Ref<Item>& b) {
		int aVal = 0;
		int bVal = 0;
		std::string aStorage;
		std::string bStorage;
		const char* const aCls = regularClassNameFor(a, aStorage);
		const char* const bCls = regularClassNameFor(b, bStorage);
		const Generator::CategoryInfo& info =
			Generator::info(Generator::Category::POTION);
		for (size_t i = 0; i < info.classes.size(); i++) {
			if (std::strcmp(aCls, info.classes[i]) == 0) {
				aVal = i < info.defaultProbsTotal.size()
				           ? static_cast<int>(info.defaultProbsTotal[i])
				           : 0;
			}
			if (std::strcmp(bCls, info.classes[i]) == 0) {
				bVal = i < info.defaultProbsTotal.size()
				           ? static_cast<int>(info.defaultProbsTotal[i])
				           : 0;
			}
		}
		return bVal - aVal;
	});
	scrolls.sort([&](const spd::Ref<Item>& a, const spd::Ref<Item>& b) {
		int aVal = 0;
		int bVal = 0;
		std::string aStorage;
		std::string bStorage;
		const char* const aCls = regularClassNameFor(a, aStorage);
		const char* const bCls = regularClassNameFor(b, bStorage);
		const Generator::CategoryInfo& info =
			Generator::info(Generator::Category::SCROLL);
		for (size_t i = 0; i < info.classes.size(); i++) {
			if (std::strcmp(aCls, info.classes[i]) == 0) {
				aVal = i < info.defaultProbsTotal.size()
				           ? static_cast<int>(info.defaultProbsTotal[i])
				           : 0;
			}
			if (std::strcmp(bCls, info.classes[i]) == 0) {
				bVal = i < info.defaultProbsTotal.size()
				           ? static_cast<int>(info.defaultProbsTotal[i])
				           : 0;
			}
		}
		return bVal - aVal;
	});

	// least valuable items go into rooms 2&3, then rooms 0&1, and finally 4&5
	const int shuffle = Random::Int(2);
	{
		const spd::Ref<Item> item = potions.remove(0);
		const int cell =
			level.pointToCell(rooms[shuffle == 1 ? 2 : 3].center());
		level.drop(item, cell);
	}
	{
		const spd::Ref<Item> item = scrolls.remove(0);
		const int cell =
			level.pointToCell(rooms[shuffle == 1 ? 3 : 2].center());
		level.drop(item, cell);
	}
	{
		const spd::Ref<Item> item = potions.remove(0);
		const int cell =
			level.pointToCell(rooms[shuffle == 1 ? 0 : 1].center());
		level.drop(item, cell);
	}
	{
		const spd::Ref<Item> item = scrolls.remove(0);
		const int cell =
			level.pointToCell(rooms[shuffle == 1 ? 1 : 0].center());
		level.drop(item, cell);
	}

	// player can only see these if they unlock the previous doors, so don't
	// count them for exploration
	{
		const spd::Ref<Item> item = potions.remove(0);
		const spd::Ref<items::Heap> heap =
			level.drop(item, shuffle == 1 ? prize1 : prize2);
		if (heap == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalPathRoom::paint: Level::drop returned null");
		}
		heap->autoExplored = true;
	}
	{
		const spd::Ref<Item> item = scrolls.remove(0);
		const spd::Ref<items::Heap> heap =
			level.drop(item, shuffle == 1 ? prize2 : prize1);
		if (heap == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalPathRoom::paint: Level::drop returned null");
		}
		heap->autoExplored = true;
	}

	level.addItemToSpawn(spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));
	level.addItemToSpawn(spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));
	level.addItemToSpawn(spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));

	entrance->set(Door::Type::REGULAR);
}

// Java: public void addRewardItem(Generator.Category cat, ArrayList<Item> items,
//                                 ArrayList<Item> dupes) (:254-287)
void CrystalPathRoom::addRewardItem(
	Generator::Category cat,
	spd::ArrayList<spd::Ref<Item>>& rewardItems,
	spd::ArrayList<spd::Ref<Item>>& dupeItems) {
	while (true) {
		const spd::Ref<Item> reward = Generator::random(cat);

		// we have to de-exotify for comparison here to weed out duplicates
		std::string rewardStorage;
		const char* rewardClass = regularClassNameFor(reward, rewardStorage);
		// `rewardClass` may point into rewardStorage; keep it alive below.

		bool dupe = false;
		for (const spd::Ref<Item>& i : rewardItems) {
			std::string iStorage;
			const char* iClass = regularClassNameFor(i, iStorage);
			if (std::strcmp(iClass, rewardClass) == 0) {
				dupeItems.add(reward);
				dupe = true;
				break;
			}
		}

		if (!dupe) {
			rewardItems.add(reward);
			return;
		}
	}
}

// Java: @Override public boolean canConnect(Point p) (:289-302)
bool CrystalPathRoom::canConnect(const Point& p) const {
	if (!Room::canConnect(p)) {
		return false;
	}
	// only place doors in the center
	if (std::abs(p.x - (right - (width() - 1) / 2.0f)) < 1.0f) {
		return true;
	}
	if (std::abs(p.y - (bottom - (height() - 1) / 2.0f)) < 1.0f) {
		return true;
	}
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:304-307)
bool CrystalPathRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceWater(Point p) (:309-312)
bool CrystalPathRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceTrap(Point p) (:314-317)
bool CrystalPathRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

bool CrystalPathRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* CrystalPathRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalPathRoom",
	CrystalPathRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
