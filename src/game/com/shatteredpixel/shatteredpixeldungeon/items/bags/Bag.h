// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bags/
//   Bag.java (258 lines)
//
// WHAT THIS IS: the base class of the hero's inventory bags. A Bag is an Item
// that owns a list of Items, answers how many it can hold, decides whether a
// given item fits, and saves its contents under Java's "inventory" key. The
// concrete bags (VelvetPouch, PotionBandolier, ...) are not ported yet; this
// class is what they will extend.
//
// REPRESENTATION DECISIONS
//  * items: spd::ArrayList<spd::Ref<Item>>. Java's ArrayList<Item> owns the
//    references, and spd::Ref is the port's item identity (compat.h).
//  * owner: a Char* BORROW. The character (Dungeon's hero) owns the bag graph;
//    a Ref here would create the same cycle the Java GC exists to collect.
//    Belongings::owner_ follows the same rule.
//  * quickUseItem: spd::Ref<Item>. Java's field keeps the item alive while the
//    bag borrows its targeting position.
//
// LOUD STUBS AND REDUCTIONS (each is documented at the method)
//  * collect(Bag): grabItems() and the quickslot placeholder pass are real;
//    the Java tail is `super.collect(container)`, and Item::collect is the
//    item foundation's loud stub. The owner/Badges lines after it are therefore
//    unreachable until Item::collect lands.
//  * grabItems(Bag): the Java body is ported; detachAll()/collect() inside it
//    are Item's loud stubs today.
//  * grabItems(): Hero::belongings.backpack does not exist yet in Belongings
//    (it kept backpackItems while Bag was unported), so a Hero owner refuses.
//  * execute(AC_OPEN): Java opens WndQuickBag. The window is UI-only and is
//    not ported, so the headless branch does nothing (the Item::updateQuickslot
//    rule for rendering-only state).
//  * image = 11 is an ItemSpriteSheet asset id; image_ keeps the base default
//    (the Dagger policy).
//  * restoreFromBundle(): Java asks each saved item to collect(this) and only
//    force-adds it when that fails. Item::collect is a loud stub, so this port
//    adds the saved items directly. That is the same intent as Item's
//    quickslot warning: keep real saves loadable, and document the divergence.
//    The loading flag is still kept and set exactly like Java's.
//
// The nested ItemIterator is Java's flattening iterator: iterating a bag also
// yields the contents of any nested bag, in Java's exact order. Its remove()
// keeps Java's own off-by-one quirk (next() increments index before remove()
// reads it) rather than silently fixing it.
#pragma once

#include <cstdint>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

// Java: public class Bag extends Item implements Iterable<Item>.
class Bag : public Item {
public:
	// Java (:40): public static final String AC_OPEN = "OPEN";
	static constexpr const char* AC_OPEN = "OPEN";

	// Java (:50): public Char owner;
	actors::Char* owner = nullptr;

	// Java (:52): public ArrayList<Item> items = new ArrayList<>();
	spd::ArrayList<spd::Ref<Item>> items;

	// Java (:59): public Item quickUseItem;
	spd::Ref<Item> quickUseItem;

	// Java's instance initializer (:42-48): defaultAction = AC_OPEN and
	// unique = true. `image = 11` is an asset id and is documented in the
	// file comment.
	Bag();
	~Bag() override = default;

	// Java (:54-56): the default container size, overridden by every
	// concrete bag. Virtual because Java subclasses override it.
	virtual int32_t capacity();

	// Java (:61-68): a quick-used item's targeting wins over the bag's.
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:70-81). The quick-use reset and the super call are real; the
	// AC_OPEN window is UI-only (see the file comment).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:83-103). See the file comment for the Item::collect stub.
	bool collect(Bag* container) override;

	// Java (:105-112). Fully ported: owner = null, clear every contained
	// item from the quickslot, update the displays.
	void onDetach() override;

	// Java (:114-118). LOUD STUB for a Hero owner (see the file comment).
	void grabItems();

	// Java (:120-133). The Java body, reaching Item's detachAll/collect stubs.
	void grabItems(Bag* container);

	// Java (:135-143).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:145-147).
	void clear();

	// Java (:149-153): drop every non-unique item, keeping bags and other
	// unique items through revival.
	void resurrect();

	// Java (:155-180). Java's keys verbatim; the collection is "inventory".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:182-191): identity, recursive through nested bags.
	bool contains(const Item* item) const;

	// Java (:193-209). Virtual: every concrete bag overrides it.
	virtual bool canHold(Item* item);

	// Java (:211-257): Iterable<Item>.iterator().
	class ItemIterator {
	public:
		explicit ItemIterator(Bag& bag);

		bool hasNext();
		spd::Ref<Item> next();
		// Java's exact body, including the index quirk (see the file
		// comment).
		void remove();

	private:
		Bag* bag_;
		int32_t index_ = 0;
		std::unique_ptr<ItemIterator> nested_;
	};

	ItemIterator iterator();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:163-164): temp flag so that bags can load their contents even
	// while the LostInventory debuff is active.
	bool loading = false;
};

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
