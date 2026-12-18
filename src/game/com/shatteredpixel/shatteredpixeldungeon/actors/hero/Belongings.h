// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Belongings (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   Belongings.java (482 lines)
//
// WHAT THIS IS: the hero's equipped slots, the Backpack and the item iterator
// over them. The slot accessors preserve Java's lost-inventory filter (a slot
// reads as null while LostInventory is active, unless the item is kept through
// it), attackingWeapon() keeps Java's precedence (thrown, then ability, then
// equipped weapon), and ItemIterator keeps Java's exact traversal order and
// its index-based remove() switch.
//
// FIELD NAME MAP (Java fields whose names collide with a C++ method of the
// same class -- the field gets the underscore, the method keeps the Java name,
// the same rule as Char's properties_/Mob's lootChance_):
//
//   Java field          C++ field           Java method that forced it
//   KindOfWeapon weapon weapon_             KindOfWeapon weapon()
//   Armor armor         armor_              Armor armor()
//   Artifact artifact   artifact_           Artifact artifact()
//   KindofMisc misc     misc_               KindofMisc misc()
//   Ring ring           ring_               Ring ring()
//   KindOfWeapon secondWep secondWep_       KindOfWeapon secondWep()
//
// BACKPACK: Java's Backpack extends Bag. The port keeps it as the nested value
// type Belongings::Backpack in the `backpack` field, so Item::collect() can use
// Java's container unchanged. Backpack::capacity() is Java's override (an
// extra slot per bag, one less while a second weapon is equipped).
//
// SAVE: the backpack's own Item/Bag keys are not written yet (the Item
// superclass block is still the unported part, see Belongings.cpp); a non-empty
// backpack refuses loudly. The six equipped slots are written with Java's keys
// verbatim.
//
// OWNERSHIP: the Belongings is a value member of Hero (Java: a field);
// `owner_` borrows the Hero. Slots hold spd::Ref, matching the port's
// item-identity rule (compat.h).
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class KindofMisc;
namespace rings {
class Ring;
}  // namespace rings
}  // namespace items

namespace actors {
namespace hero {

class Hero;

class Belongings {
public:
	// Java: public static class Backpack extends Bag (:54-71).
	class Backpack : public items::bags::Bag {
	public:
		// Java (:58-70): the base capacity, one extra slot per contained bag,
		// one less while the hero's second weapon occupies a slot.
		int32_t capacity() override;
	};

	explicit Belongings(Hero* owner);

	// Java (:73): public Backpack backpack; -- a value member here (the bag
	// graph is owned by the hero).
	Backpack backpack;

	// Java (:82-95): the equipped slots and the temporary-weapon slots.
	spd::Ref<items::KindOfWeapon> weapon_;
	spd::Ref<items::armor::Armor> armor_;
	spd::Ref<items::artifacts::Artifact> artifact_;
	spd::Ref<items::KindofMisc> misc_;
	spd::Ref<items::rings::Ring> ring_;

	// used when thrown weapons temporarily become the current weapon
	spd::Ref<items::KindOfWeapon> thrownWeapon;
	// used to ensure that the duelist always uses the weapon she's using the
	// ability of
	spd::Ref<items::KindOfWeapon> abilityWeapon;
	// used by the champion subclass
	spd::Ref<items::KindOfWeapon> secondWep_;

	// Java (:102-106): thrown, then ability, then equipped weapon.
	spd::Ref<items::KindOfWeapon> attackingWeapon() const;

	// Java (:110-116): the cached LostInventory state.
	void lostInventory(bool val);
	bool lostInventory() const;

	// Java (:118-164): the lost-inventory filtered accessors. Java's methods
	// are non-const; the port marks them const because the filter only reads.
	spd::Ref<items::KindOfWeapon> weapon() const;
	spd::Ref<items::armor::Armor> armor() const;
	spd::Ref<items::artifacts::Artifact> artifact() const;
	spd::Ref<items::KindofMisc> misc() const;
	spd::Ref<items::rings::Ring> ring() const;
	spd::Ref<items::KindOfWeapon> secondWep() const;

	// Java (:254-267). The generic <T extends Item> is the caller's
	// static_cast after the dotted-name isInstanceOf check (-fno-rtti).
	spd::Ref<items::Item> getItem(const char* javaClassName);

	// Java (:238-251, "ignores lost inventory debuff"): every bag the hero
	// carries, the backpack first, then each Bag the iterator reaches (it
	// flattens nested bags). Non-owning borrows, like Java's returned
	// references: the hero owns the bag graph.
	std::vector<items::bags::Bag*> getBags();

	// Java (:285-298): identity, not equals().
	bool contains(const items::Item* contains);

	// Java (:300-313): the first *other* item that similar.isSimilar().
	spd::Ref<items::Item> getSimilar(const items::Item* similar);

	// Java (:216-223): the equipped slots and the backpack list.
	void clear();

	// Java (:225-236): fills the preview's armor tier from the saved armor
	// slot (ClassArmor counts as tier 6).
	static void preview(GamesInProgress::Info& info, spd::Bundle& bundle);

	// Java: public static boolean bundleRestoring = false; (:188). True while
	// restoreFromBundle() rebuilds the inventory; Java's Item.restoreFromBundle
	// reads it to put saved quickslot entries back into Dungeon.quickslot
	// (Item.java:619-623). Set and cleared inside restoreFromBundle().
	inline static bool bundleRestoring = false;

	// Java (:176-214). The represented subset; see Belongings.cpp for every
	// key and every refusal.
	void storeInBundle(spd::Bundle& bundle) const;
	void restoreFromBundle(spd::Bundle& bundle);

	// Java (:417-481): for-each over equipped slots then backpack items.
	class ItemIterator {
	public:
		explicit ItemIterator(Belongings& owner);

		bool hasNext();
		spd::Ref<items::Item> next();
		// Java's exact index-based switch, quirks included (:457-480).
		void remove();

	private:
		Belongings& owner_;
		int32_t index = 0;

		// Java's `Item[] equipped` snapshot, in Java's order.
		spd::Ref<items::Item> equipped_[6];
		int32_t backpackIndex = 6;
		// Java's backpack.iterator(): the Bag iterator flattens nested bags.
		items::bags::Bag::ItemIterator backpackIterator;
	};

	ItemIterator iterator();

private:
	// Java: private Hero owner; (:52).
	Hero* owner_;

	// Java: private boolean lostInvent; (:109) -- cached LostInventory state.
	bool lostInvent = false;

	// Java's `equipped[index]` read for the iterator.
	spd::Ref<items::Item> equippedAt(int32_t index) const;
};

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
