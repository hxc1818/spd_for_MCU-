// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ShopRoom
// (SPN v4.0.3). See ShopRoom.h for what is ported and what is still a TODO.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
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

// Java: Math.max(7, (int)(Math.sqrt(spacesNeeded())+3)) (:73/:77).
// std::sqrt is Java's double Math.sqrt and the cast truncates toward zero,
// exactly like Java's (int) cast for the positive values here.
int shopMinSize(int spacesNeeded) {
	return spd::Math::max(
		7, static_cast<int>(std::sqrt(static_cast<double>(spacesNeeded)) + 3.0));
}

// Java: new LeatherArmor().identify(false) -- identify(false) never touches
// the hero, so it is fully ported.
template <class T>
spd::Ref<Item> identified(spd::Ref<T> item) {
	item->identify(false);
	return item;
}

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ShopRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// ---------------------------------------------------------------------------
// Size (:71-98)
// ---------------------------------------------------------------------------

// Java: @Override public int minWidth() (:71-74)
int ShopRoom::minWidth() const {
	return shopMinSize(spacesNeeded());
}

// Java: @Override public int minHeight() (:76-79)
int ShopRoom::minHeight() const {
	return shopMinSize(spacesNeeded());
}

// Java inherits SpecialRoom's maxWidth()/maxHeight() (SpecialRoom.java:38/45).
int ShopRoom::maxWidth() const {
	return SpecialRoom::maxWidth();
}

int ShopRoom::maxHeight() const {
	return SpecialRoom::maxHeight();
}

// Java: public int spacesNeeded() (:81-98)
int ShopRoom::spacesNeeded() const {
	if (!itemsGenerated_) {
		itemsToSpawn = generateItems();
		itemsGenerated_ = true;
	}

	int spacesNeeded = itemsToSpawn.size();
	for (const spd::Ref<Item>& i : itemsToSpawn) {
		// Java: if (i instanceof TimekeepersHourglass.sandBag) spacesNeeded--;
		// TODO(TimekeepersHourglass): the artifact and its sandBag are not
		// ported, so no such item can be in the list yet.
		(void)i;
	}
	// Java adds 4 for the maximum possible number of sandbags (so the room
	// size does not depend on the hero's hourglass), then 1 for the keeper.
	spacesNeeded += 4;
	spacesNeeded++;
	return spacesNeeded;
}

// ---------------------------------------------------------------------------
// Painting (:100-128)
// ---------------------------------------------------------------------------

// Java: public void paint(Level level) (:100-113)
void ShopRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	placeShopkeeper(level);
	placeItems(level);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"ShopRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:115-118): no wandering or teleporting into shops.
bool ShopRoom::canPlaceCharacter(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Java: protected void placeShopkeeper(Level level) (:120-128)
void ShopRoom::placeShopkeeper(Level& level) {
	// Java evaluates level.pointToCell(center()) here, and Room.center() can
	// draw up to two Random.Int(2)s for odd dimensions. Draw them even though
	// the mob cannot be built, so the RNG stream matches Java.
	(void)center();

	// TODO(Shopkeeper): the NPC mob is not ported. Java:
	//   int pos = level.pointToCell(center());
	//   Mob shopkeeper = new Shopkeeper();
	//   shopkeeper.pos = pos;
	//   level.mobs.add(shopkeeper);
	// level.mobs is a HashSet<Ref<Mob>>, so the Java lines restore unchanged
	// once Shopkeeper lands.
	(void)level;
}

// Java: protected void placeItems(Level level) (:130-225)
void ShopRoom::placeItems(Level& level) {
	if (!itemsGenerated_) {
		itemsToSpawn = generateItems();
		itemsGenerated_ = true;
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java: new Point(entrance()) dereferences a null Door.
		spd::throwJavaException(
			"NullPointerException",
			"ShopRoom::placeItems(): no entrance Door connected");
	}

	Point entryInset(entranceDoor->x, entranceDoor->y);
	if (entryInset.y == top) {
		entryInset.y++;
	} else if (entryInset.y == bottom) {
		entryInset.y--;
	} else if (entryInset.x == left) {
		entryInset.x++;
	} else {
		entryInset.x--;
	}

	Point curItemPlace = entryInset.clone();
	int inset = 1;

	// Java iterates itemsToSpawn.toArray(new Item[0]): a snapshot, while the
	// body removes from the live list.
	const std::vector<spd::Ref<Item>> snapshot = itemsToSpawn.toArray();
	for (const spd::Ref<Item>& item : snapshot) {
		// Place items in a clockwise pattern.
		if (curItemPlace.x == left + inset && curItemPlace.y != top + inset) {
			curItemPlace.y--;
		} else if (curItemPlace.y == top + inset &&
		           curItemPlace.x != right - inset) {
			curItemPlace.x++;
		} else if (curItemPlace.x == right - inset &&
		           curItemPlace.y != bottom - inset) {
			curItemPlace.y++;
		} else {
			curItemPlace.x--;
		}

		// Once we get to the inset from the entrance again, move another cell
		// inward and loop.
		if (curItemPlace.equals(entryInset)) {
			if (entryInset.y == top + inset) {
				entryInset.y++;
			} else if (entryInset.y == bottom - inset) {
				entryInset.y--;
			}
			if (entryInset.x == left + inset) {
				entryInset.x++;
			} else if (entryInset.x == right - inset) {
				entryInset.x--;
			}
			inset++;

			if (inset > (spd::Math::min(width(), height()) - 3) / 2) {
				break;  // out of space!
			}

			curItemPlace = entryInset.clone();

			// Make sure to step forward again.
			if (curItemPlace.x == left + inset &&
			    curItemPlace.y != top + inset) {
				curItemPlace.y--;
			} else if (curItemPlace.y == top + inset &&
			           curItemPlace.x != right - inset) {
				curItemPlace.x++;
			} else if (curItemPlace.x == right - inset &&
			           curItemPlace.y != bottom - inset) {
				curItemPlace.y++;
			} else {
				curItemPlace.x--;
			}
		}

		const int cell = level.pointToCell(curItemPlace);
		// Prevents high grass from being trampled, potentially dropping
		// dew/seeds onto shop items.
		if (mapAt(level, cell) == Terrain::HIGH_GRASS) {
			Level::set(cell, Terrain::GRASS, &level);
			// Java: GameScene.updateMap(cell) -- rendering only.
		}
		const spd::Ref<Heap> heap = level.drop(item, cell);
		if (heap == nullptr) {
			// Java: level.drop(...).type -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"ShopRoom::placeItems(): Level::drop returned null");
		}
		heap->type = Heap::Type::FOR_SALE;
		itemsToSpawn.remove(item);
	}

	// Not enough space to place everything neatly: fill in anything left.
	if (!itemsToSpawn.isEmpty()) {
		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if ((mapAt(level, cell) == Terrain::EMPTY_SP ||
			     mapAt(level, cell) == Terrain::EMPTY) &&
			    level.heaps.get(cell) == nullptr &&
			    level.findMob(cell) == nullptr) {
				const spd::Ref<Heap> heap =
					level.drop(itemsToSpawn.remove(0), cell);
				if (heap == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"ShopRoom::placeItems(): Level::drop returned null");
				}
				heap->type = Heap::Type::FOR_SALE;
			}
			if (itemsToSpawn.isEmpty()) {
				break;
			}
		}
	}

	if (!itemsToSpawn.isEmpty()) {
		// Java: ShatteredPixelDungeon.reportException(
		//           new RuntimeException("failed to place all items in a
		//           shop!"));
		spd::javaLog("ShopRoom: failed to place all items in a shop!");
	}
}

// ---------------------------------------------------------------------------
// Stock (:227-408)
// ---------------------------------------------------------------------------

// Java: protected static ArrayList<Item> generateItems() (:227-364)
spd::ArrayList<spd::Ref<Item>> ShopRoom::generateItems() {
	spd::ArrayList<spd::Ref<Item>> itemsToSpawn;

	// Java switches on Dungeon.depth and picks a weapon/missile tier plus one
	// armour. Every armour below is ported.
	int wepTier = 1;
	switch (Dungeon::depth) {
	case 11:
		wepTier = 2;
		itemsToSpawn.add(identified(spd::makeRef<items::armor::MailArmor>()));
		break;
	case 16:
		wepTier = 3;
		itemsToSpawn.add(identified(spd::makeRef<items::armor::ScaleArmor>()));
		break;
	case 20:
	case 21:
		wepTier = 4;
		itemsToSpawn.add(identified(spd::makeRef<items::armor::PlateArmor>()));
		// TODO(items): Java also adds three Torch here; Torch is not ported.
		break;
	case 6:
	default:
		wepTier = 1;
		itemsToSpawn.add(identified(spd::makeRef<items::armor::LeatherArmor>()));
		break;
	}

	// Java: w = (MeleeWeapon) Generator.random(Generator.wepTiers[tier]);
	// TODO(weapons): Generator is ported, but the tier tables still name
	// mostly-unported melee weapons and a selection of one aborts. Once every
	// tier entry is ported, restore the Java line and the enchant/cursed/
	// level(0)/identify(false) block below it.
	(void)Generator::wepTiers()[static_cast<size_t>(wepTier - 1)];

	// Java: m = (MissileWeapon) Generator.random(Generator.misTiers[tier]);
	// TODO(missiles): no MissileWeapon is ported.
	(void)Generator::misTiers()[static_cast<size_t>(wepTier - 1)];

	// Java: itemsToSpawn.add(TippedDart.randomTipped(2));
	// TODO(darts): TippedDart is not ported.

	// Java: itemsToSpawn.add(new Alchemize().quantity(Random.IntRange(2, 3)));
	// TODO(spells): Alchemize is not ported. The draw is kept so the stream
	// stays as close to Java as this partial port allows.
	(void)Random::IntRange(2, 3);

	// Java: Bag bag = ChooseBag(Dungeon.hero.belongings);
	// TODO(bags): Bag, Backpack and the four bag subclasses are not ported.
	// ChooseBag() would return null here (Java's own "no bags left" result),
	// so no bag is added.

	// Java: itemsToSpawn.add(new PotionOfHealing());
	// TODO(potions): PotionOfHealing is not ported.
	// Java: itemsToSpawn.add(Generator.randomUsingDefaults(POTION)); twice.
	// TODO(potions): the Generator draw can select an unported potion, and the
	// exotic conversion is unported too.

	// Java: ScrollOfIdentify / ScrollOfRemoveCurse / ScrollOfMagicMapping.
	// TODO(scrolls): none of the three is ported.

	// Java: for (int i = 0; i < 2; i++) itemsToSpawn.add(Random.Int(2) == 0 ?
	//       Generator.randomUsingDefaults(POTION) :
	//       Generator.randomUsingDefaults(SCROLL));
	for (int i = 0; i < 2; i++) {
		// The coin flip is kept; the Generator draw is not (see above).
		(void)Random::Int(2);
	}

	// Java: itemsToSpawn.add(new SmallRation()); twice. SmallRation IS ported.
	itemsToSpawn.add(spd::makeRef<items::food::SmallRation>());
	itemsToSpawn.add(spd::makeRef<items::food::SmallRation>());

	// Java: switch (Random.Int(4)) { Bomb / Bomb.DoubleBomb / Honeypot }.
	// TODO(items): Bomb, DoubleBomb and Honeypot are not ported; the draw is
	// kept.
	(void)Random::Int(4);

	// Java: itemsToSpawn.add(new Ankh());
	// TODO(items): Ankh is not ported.
	// Java: itemsToSpawn.add(new StoneOfAugmentation());
	// TODO(items): StoneOfAugmentation is not ported.

	// Java: TimekeepersHourglass hourglass =
	//           Dungeon.hero.belongings.getItem(TimekeepersHourglass.class);
	//       ... adds sandBag() and increments hourglass.sandBags.
	// TODO(TimekeepersHourglass): the artifact and its sandBag are not ported,
	// so neither the hero lookup nor the bags can exist.

	// Java: rare = switch (Random.Int(10)) { 0: WAND, 1: RING, 2: ARTIFACT,
	//        default: Stylus }, then cursed = false; cursedKnown = true.
	// TODO(items): the wand and ring Generator draws can select unported
	// classes, the artifact family is unported, and Stylus is unported. The
	// draw is kept.
	(void)Random::Int(10);

	// Java: Random.pushGenerator(Random.Long());
	//       Random.shuffle(itemsToSpawn);
	//       Random.popGenerator();
	// Uses a fresh generator so shop stock does not disturb levelgen RNG.
	Random::pushGenerator(Random::Long());
	Random::shuffle(itemsToSpawn.vec());
	Random::popGenerator();

	return itemsToSpawn;
}

// ---------------------------------------------------------------------------
// Type test and registry
// ---------------------------------------------------------------------------

bool ShopRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* ShopRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ShopRoom",
	ShopRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
