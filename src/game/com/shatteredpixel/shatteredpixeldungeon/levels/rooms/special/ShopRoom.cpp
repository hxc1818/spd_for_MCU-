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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Stylus.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Torch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/PotionBandolier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/ScrollHolder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Alchemize.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAugmentation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
		if (i->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
				"TimekeepersHourglass$sandBag")) {
			spacesNeeded--;
		}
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
	const int pos = level.pointToCell(center());

	spd::Ref<actors::mobs::Mob> shopkeeper =
		spd::makeRef<actors::mobs::npcs::Shopkeeper>();
	shopkeeper->pos = pos;
	level.mobs.add(shopkeeper);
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
			scenes::GameScene::updateMap(cell);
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
		itemsToSpawn.add(spd::makeRef<items::Torch>());
		itemsToSpawn.add(spd::makeRef<items::Torch>());
		itemsToSpawn.add(spd::makeRef<items::Torch>());
		break;
	case 6:
	default:
		wepTier = 1;
		itemsToSpawn.add(identified(spd::makeRef<items::armor::LeatherArmor>()));
		break;
	}

	// Java: w = (MeleeWeapon) Generator.random(Generator.wepTiers[tier]);
	//       w.enchant(null); w.cursed = false; w.level(0); w.identify(false);
	//       itemsToSpawn.add(w);
	// GUARDED: Weapon::random() is still a loud stub (Weapon.cpp: it needs
	// Enchantment and ParchmentScrap), so the Generator draw would abort. The
	// tier lookup is kept so the depth-to-tier mapping cannot silently drift.
	(void)Generator::wepTiers()[static_cast<size_t>(wepTier - 1)];

	// Java: m = (MissileWeapon) Generator.random(Generator.misTiers[tier]);
	//       ... the same enchant/cursed/level/identify block, then add.
	// GUARDED: MissileWeapon::random() is still a loud stub (it needs
	// Enchantment).
	(void)Generator::misTiers()[static_cast<size_t>(wepTier - 1)];

	// Java: itemsToSpawn.add(TippedDart.randomTipped(2));
	itemsToSpawn.add(items::weapon::missiles::darts::TippedDart::randomTipped(2));

	// Java: itemsToSpawn.add(new Alchemize().quantity(Random.IntRange(2, 3)));
	spd::Ref<items::spells::Alchemize> alchemize =
		spd::makeRef<items::spells::Alchemize>();
	alchemize->quantity(Random::IntRange(2, 3));
	itemsToSpawn.add(alchemize);

	// Java: Bag bag = ChooseBag(Dungeon.hero.belongings);
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"ShopRoom::generateItems(): Dungeon.hero is null");
	}
	spd::Ref<items::bags::Bag> bag = ChooseBag(Dungeon::hero->belongings);
	if (bag != nullptr) {
		itemsToSpawn.add(bag);
	}

	// Java: itemsToSpawn.add(new PotionOfHealing());
	itemsToSpawn.add(spd::makeRef<items::potions::PotionOfHealing>());
	// Java: itemsToSpawn.add(Generator.randomUsingDefaults(POTION)); twice.
	itemsToSpawn.add(Generator::randomUsingDefaults(Generator::Category::POTION));
	itemsToSpawn.add(Generator::randomUsingDefaults(Generator::Category::POTION));

	// Java: ScrollOfIdentify / ScrollOfRemoveCurse / ScrollOfMagicMapping.
	itemsToSpawn.add(spd::makeRef<items::scrolls::ScrollOfIdentify>());
	itemsToSpawn.add(spd::makeRef<items::scrolls::ScrollOfRemoveCurse>());
	itemsToSpawn.add(spd::makeRef<items::scrolls::ScrollOfMagicMapping>());

	// Java: for (int i = 0; i < 2; i++) itemsToSpawn.add(Random.Int(2) == 0 ?
	//       Generator.randomUsingDefaults(POTION) :
	//       Generator.randomUsingDefaults(SCROLL));
	for (int i = 0; i < 2; i++) {
		itemsToSpawn.add(Random::Int(2) == 0
			? Generator::randomUsingDefaults(Generator::Category::POTION)
			: Generator::randomUsingDefaults(Generator::Category::SCROLL));
	}

	// Java: itemsToSpawn.add(new SmallRation()); twice.
	itemsToSpawn.add(spd::makeRef<items::food::SmallRation>());
	itemsToSpawn.add(spd::makeRef<items::food::SmallRation>());

	// Java: switch (Random.Int(4)) { Bomb / Bomb.DoubleBomb / Honeypot }.
	switch (Random::Int(4)) {
	case 0:
		itemsToSpawn.add(spd::makeRef<items::bombs::Bomb>());
		break;
	case 1:
	case 2:
		itemsToSpawn.add(spd::makeRef<items::bombs::Bomb::DoubleBomb>());
		break;
	case 3:
		itemsToSpawn.add(spd::makeRef<items::Honeypot>());
		break;
	}

	// Java: itemsToSpawn.add(new Ankh());
	itemsToSpawn.add(spd::makeRef<items::Ankh>());
	// Java: itemsToSpawn.add(new StoneOfAugmentation());
	itemsToSpawn.add(spd::makeRef<items::stones::StoneOfAugmentation>());

	// Java: TimekeepersHourglass hourglass =
	//           Dungeon.hero.belongings.getItem(TimekeepersHourglass.class);
	const spd::Ref<Item> hourglassItem = Dungeon::hero->belongings.getItem(
		"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
		"TimekeepersHourglass");
	if (hourglassItem != nullptr) {
		const spd::Ref<items::artifacts::TimekeepersHourglass> hourglass =
			std::static_pointer_cast<items::artifacts::TimekeepersHourglass>(
				hourglassItem);
		if (hourglass->isIdentified() && !hourglass->cursed) {
			int bags = 0;
			// creates the given float percent of the remaining bags to be
			// dropped; this way players who get the hourglass late can still
			// max it, usually.
			switch (Dungeon::depth) {
			case 6:
				bags = static_cast<int>(std::ceil(
					(5 - hourglass->sandBags) * 0.20f));
				break;
			case 11:
				bags = static_cast<int>(std::ceil(
					(5 - hourglass->sandBags) * 0.25f));
				break;
			case 16:
				bags = static_cast<int>(std::ceil(
					(5 - hourglass->sandBags) * 0.50f));
				break;
			case 20:
			case 21:
				bags = static_cast<int>(std::ceil(
					(5 - hourglass->sandBags) * 0.80f));
				break;
			}
			for (int i = 1; i <= bags; i++) {
				itemsToSpawn.add(
					spd::makeRef<items::artifacts::TimekeepersHourglass::sandBag>());
				hourglass->sandBags++;
			}
		}
	}

	// Java: rare = switch (Random.Int(10)) { 0: WAND, 1: RING, 2: ARTIFACT,
	//        default: Stylus }
	spd::Ref<Item> rare;
	switch (Random::Int(10)) {
	case 0:
		rare = Generator::random(Generator::Category::WAND);
		rare->level(0);
		break;
	case 1:
		rare = Generator::random(Generator::Category::RING);
		rare->level(0);
		break;
	case 2:
		rare = Generator::random(Generator::Category::ARTIFACT);
		break;
	default:
		rare = spd::makeRef<items::Stylus>();
		break;
	}
	// Java: rare.cursed = false; rare.cursedKnown = true;
	rare->cursed = false;
	rare->cursedKnown = true;
	itemsToSpawn.add(rare);

	// Java: Random.pushGenerator(Random.Long());
	//       Random.shuffle(itemsToSpawn);
	//       Random.popGenerator();
	// Uses a fresh generator so shop stock does not disturb levelgen RNG.
	Random::pushGenerator(Random::Long());
	Random::shuffle(itemsToSpawn.vec());
	Random::popGenerator();

	return itemsToSpawn;
}

// Java: protected static Bag ChooseBag(Belongings pack) (:366-408)
spd::Ref<items::bags::Bag> ShopRoom::ChooseBag(
	actors::hero::Belongings& pack) {
	// Java's HashMap of candidate bags. The port keeps insertion order (the
	// codebase's deterministic replacement for HashMap iteration order); the
	// selection below is "strictly greater", so the order only decides which
	// bag wins an exact tie, exactly as it does in Java's unspecified order.
	struct Candidate {
		spd::Ref<items::bags::Bag> bag;
		int count;
	};
	std::vector<Candidate> bags;

	if (!Dungeon::LimitedDrops::VELVET_POUCH.dropped()) {
		bags.push_back({spd::makeRef<items::bags::VelvetPouch>(), 1});
	}
	if (!Dungeon::LimitedDrops::SCROLL_HOLDER.dropped()) {
		bags.push_back({spd::makeRef<items::bags::ScrollHolder>(), 0});
	}
	if (!Dungeon::LimitedDrops::POTION_BANDOLIER.dropped()) {
		bags.push_back({spd::makeRef<items::bags::PotionBandolier>(), 0});
	}
	if (!Dungeon::LimitedDrops::MAGICAL_HOLSTER.dropped()) {
		bags.push_back({spd::makeRef<items::bags::MagicalHolster>(), 0});
	}

	if (bags.empty()) {
		return nullptr;
	}

	// count up items in the main bag
	for (const spd::Ref<Item>& item : pack.backpack.items) {
		for (Candidate& candidate : bags) {
			if (candidate.bag->canHold(item.get())) {
				candidate.count++;
			}
		}
	}

	// find which bag will result in most inventory savings, drop that
	Candidate* bestBag = nullptr;
	for (Candidate& candidate : bags) {
		if (bestBag == nullptr || candidate.count > bestBag->count) {
			bestBag = &candidate;
		}
	}

	if (bestBag->bag->isInstanceOf(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch")) {
		Dungeon::LimitedDrops::VELVET_POUCH.drop();
	} else if (bestBag->bag->isInstanceOf(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder")) {
		Dungeon::LimitedDrops::SCROLL_HOLDER.drop();
	} else if (bestBag->bag->isInstanceOf(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags."
			"PotionBandolier")) {
		Dungeon::LimitedDrops::POTION_BANDOLIER.drop();
	} else if (bestBag->bag->isInstanceOf(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags."
			"MagicalHolster")) {
		Dungeon::LimitedDrops::MAGICAL_HOLSTER.drop();
	}

	return bestBag->bag;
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
