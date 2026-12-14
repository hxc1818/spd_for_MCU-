// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Belongings (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   Belongings.java (482 lines)
//
// WHAT THIS IS: the hero's equipped slots and the item iterator over them.
// The slot accessors preserve Java's lost-inventory filter (a slot reads as
// null while LostInventory is active, unless the item is kept through it),
// attackingWeapon() keeps Java's precedence (thrown, then ability, then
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
// SLOT TYPES: weapon/armor/thrownWeapon/abilityWeapon/secondWep hold the
// ported item bases (KindOfWeapon, Armor). KindofMisc and Ring are ported too;
// Artifact is not, so its slot is a Ref to a forward-declared class: always
// empty in this build. Touching it when non-null is a loud refusal (the
// accessor's keptThroughLostInventory() cannot be called on an incomplete
// type); the iterator refuses a non-null one for the same reason.
//
// BACKPACK: Java's Backpack extends Bag, and Bag is unported. The port keeps
// the backpack's item list (`backpackItems`, empty in this build) and
// documents the divergence: getBags()/Bag capacity/collect are not here, and
// a save with backpack contents is refused. The iterator walks it after the
// equipped slots, exactly like Java's ItemIterator.
//
// NOT PORTED (no ported caller; each needs unported classes):
//   * Backpack.capacity() (:58-70) -- Bag, Dungeon.hero.
//   * store/restore's Item superclass block of the Backpack -- Bag extends
//     Item; see the .cpp note on the "items" key.
//   * clear()'s Bag half, preview() (:225-236), getBags() (:239-251),
//     getAllItems()/getAllSimilar() (:269-329), identify() (:332-336),
//     observe() (:338-393), uncurseEquipped() (:395-397),
//     randomUnequipped() (:399-403), charge() (:405-415) -- all need items,
//     buffs, Badges or the UI. stubs where a caller could exist.
//
// OWNERSHIP: the Belongings is a value member of Hero (Java: a field);
// `owner_` borrows the Hero. Slots hold spd::Ref, matching the port's
// item-identity rule (compat.h).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
class Artifact;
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
	explicit Belongings(Hero* owner);

	// Java (:82-95): the equipped slots and the temporary-weapon slots.
	spd::Ref<items::KindOfWeapon> weapon_;
	spd::Ref<items::armor::Armor> armor_;
	spd::Ref<items::Artifact> artifact_;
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
	spd::Ref<items::Artifact> artifact() const;
	spd::Ref<items::KindofMisc> misc() const;
	spd::Ref<items::rings::Ring> ring() const;
	spd::Ref<items::KindOfWeapon> secondWep() const;

	// Java (:254-267). The generic <T extends Item> is the caller's
	// static_cast after the dotted-name isInstanceOf check (-fno-rtti).
	spd::Ref<items::Item> getItem(const char* javaClassName);

	// Java (:285-298): identity, not equals().
	bool contains(const items::Item* contains);

	// Java (:300-313): the first *other* item that similar.isSimilar().
	spd::Ref<items::Item> getSimilar(const items::Item* similar);

	// Java (:216-223): the equipped slots and the backpack list.
	void clear();

	// Java (:176-214). The representable subset only; see Belongings.cpp for
	// every key and every refusal.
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

		// Java's `Item[] equipped` snapshot, in Java's order. Indices 2..4
		// (artifact/misc/ring) are always empty here -- the constructor
		// refuses if the owner has one.
		spd::Ref<items::Item> equipped_[6];
		int32_t backpackIndex = 6;
		size_t backpackCursor = 0;
		size_t lastBackpack = 0;
		bool hasLastBackpack = false;
	};

	ItemIterator iterator();

private:
	// Java: private Hero owner; (:52).
	Hero* owner_;

	// Java: private boolean lostInvent; (:109) -- cached LostInventory state.
	bool lostInvent = false;

	// The Backpack's item list (Bag is unported, see the header).
	spd::ArrayList<spd::Ref<items::Item>> backpackItems;

	// Java's `equipped[index]` read for the iterator. Refuses for the three
	// unported slot types when non-null.
	spd::Ref<items::Item> equippedAt(int32_t index) const;
};

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
