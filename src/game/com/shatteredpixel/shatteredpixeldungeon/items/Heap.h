// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Heap
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/Heap.java
//   (467 lines)
// for the heap itself: pos, type, the item collection, add/remove/pickup/drop/
// merge/replace, peek, emptiness, the Bundlable format with Java's exact keys,
// and Java's Type.valueOf() derivation of `type` on restore (unknown names are
// an IllegalArgumentException, not a silent HEAP).
//
// WHAT IS A LOUD STUB (aborts naming the missing class/method): only the
// DocumentPage half of restoreFromBundle's journal pruning (DocumentPage's
// abstract document() has no honest value: journal.Document is a static-only
// class with no instances). Everything else is the real Java body:
// open() (Wraith, RingOfWealth, CellEmitter, Speck, Sample, GLog, Dungeon.fail
// -- open(TOMB)/the haunted branch still abort *inside* Wraith::spawnAt for
// its own RatSkull/TormentedSpirit gap, not here), the sprite refreshes
// (ItemSprite), burn()/explode()/freeze()'s content-family branches (Scroll,
// Dewdrop, MysteryMeat, ChargrilledMeat, FrozenCarpaccio, Bomb, Potion,
// Honeypot.ShatteredPot), burnFX/evaporateFX, the FOR_SALE title
// (Shopkeeper.sellPrice), the CRYSTAL_CHEST info (Artifact/Wand/Ring) and the
// Guidebook pruning. destroy() is fully ported but, like Java, needs
// Dungeon.level (a null level is Java's NPE and aborts here).
//
// CONTENT-FAMILY BRANCHES: Java tests `instanceof Scroll`. With no RTTI the
// port tests Item::isInstanceOf(<base class name>), the same contract
// Buff::isInstanceOf already establishes; each ported content class's
// isInstanceOf must chain to the base name (the documented hazard).
//
// OWNERSHIP: a Heap holds Ref<Item> (Java's LinkedList<Item> pins its items),
// exactly like Level::heaps holds Ref<Heap>. The sprite field is a non-owning
// borrow: GameScene owns sprites, the heap only points at one (Java: the heap
// field is the reference, the scene owns the visual). It is null in the
// headless build, the same representation Char::sprite uses.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_linkedlist.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}
}  // namespace actors
namespace sprites {
class ItemSprite;
}
namespace messages {
struct MessageClass;
}

namespace items {

class Heap : public spd::Bundlable {
public:
	// Java (:62-71): public enum Type { HEAP, FOR_SALE, CHEST, ... }.
	// A scoped enum keeps the Java spelling of the constants; the save format
	// stores the constant NAME, which typeNames() supplies in declaration
	// order.
	enum class Type {
		HEAP,
		FOR_SALE,
		CHEST,
		LOCKED_CHEST,
		CRYSTAL_CHEST,
		TOMB,
		SKELETON,
		REMAINS
	};

	// Java: Type.valueOf(bundle.getString(TYPE)) -- declaration order, and an
	// unknown name is an IllegalArgumentException (Enum.valueOf), never a
	// silent default. Exposed so the derivation is testable.
	static Type typeValueOf(const spd::String& name);

	// The constant names in declaration order (save format and tests).
	static const char* const* typeNames();

	// Java (:72): public Type type = Type.HEAP;
	Type type = Type::HEAP;

	// Java (:74): public int pos = 0;
	int32_t pos = 0;

	// Java (:76): public ItemSprite sprite; -- non-owning, null headless.
	sprites::ItemSprite* sprite = nullptr;

	// Java (:77-80): public boolean seen/haunted/autoExplored/hidden;
	bool seen = false;
	bool haunted = false;
	bool autoExplored = false;
	bool hidden = false;

	// Java (:82): public LinkedList<Item> items = new LinkedList<>();
	spd::LinkedList<spd::Ref<Item>> items;

	// Java (:84-116). Real body; a null hero is Java's NPE.
	void open(actors::hero::Hero* hero);

	// Java (:118-127). Fully ported.
	Heap& setHauntedIfCursed();

	// Java (:129-131).
	int size() const;

	// Java (:133-147).
	spd::Ref<Item> pickUp();

	// Java (:149-151).
	spd::Ref<Item> peek() const;

	// Java (:153-188). Full stacking/ordering logic, the sprite refresh and
	// the TippedDart lost-darts tail.
	void drop(spd::Ref<Item> item);

	// Java (:190-203). Fully ported.
	void replace(spd::Ref<Item> a, spd::Ref<Item> b);

	// Java (:205-213). destroy() needs Dungeon.level, exactly like Java.
	void remove(spd::Ref<Item> a);

	// Java (:215-264), (:266-319), (:321-348).
	void burn();
	void explode();
	void freeze();

	// Java (:350-357). The particle halves skip when CellEmitter has no
	// GameScene (headless); the sounds are the real Sample calls.
	static void burnFX(int32_t pos);
	static void evaporateFX(int32_t pos);

	// Java (:359-361).
	bool isEmpty() const;

	// Java (:363-369). Needs Dungeon.level; a null one is Java's NPE.
	void destroy();

	// Java (:371-419). The Messages half is ported where the item/type is.
	spd::String title();
	spd::String info();

	// Java (:421-465). Keys verbatim.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// The Messages class chain: Heap -> java.lang.Object.
	const messages::MessageClass* messageClass() const;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
