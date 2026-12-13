// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Heap
// (SPN v4.0.3), implementation. Heap.h owns the port's scope and stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Heap";

// Java (:421-427) save keys, private in Java.
const char* const POS = "pos";
const char* const SEEN = "seen";
const char* const TYPE = "type";
const char* const ITEMS = "items";
const char* const HAUNTED = "haunted";
const char* const AUTO_EXPLORED = "auto_explored";
const char* const HIDDEN = "hidden";

// The JVM binary names of the content families the instanceof branches test.
// None is ported yet; see Heap.h's CONTENT-FAMILY note.
const char* const LOST_BACKPACK =
	"com.shatteredpixel.shatteredpixeldungeon.items.LostBackpack";
const char* const SCROLL =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const DEWDROP =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";
const char* const MYSTERY_MEAT =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const FROZEN_CARPACCIO =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";
const char* const BOMB =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const POTION =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const HONEYPOT_SHATTERED_POT =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";
const char* const EQUIPABLE_ITEM =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const DOCUMENT_PAGE =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.DocumentPage";
const char* const GUIDEBOOK =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook";

// Java enum declaration order (:62-71).
const char* const TYPE_NAMES[] = {"HEAP",     "FOR_SALE", "CHEST",
                                  "LOCKED_CHEST", "CRYSTAL_CHEST",
                                  "TOMB",     "SKELETON", "REMAINS"};

// SEAM default: TippedDart.lostDarts starts at 0 (Java field initial value).
int32_t noLostDarts() {
	return 0;
}
Heap::LostDartsProvider g_lostDarts = &noLostDarts;

}  // namespace

void Heap::setLostDartsProvider(LostDartsProvider provider) {
	g_lostDarts = provider != nullptr ? provider : &noLostDarts;
}

// ---------------------------------------------------------------------------
// Type
// ---------------------------------------------------------------------------

// Java: Type.valueOf(name). Enum.valueOf throws IllegalArgumentException on an
// unknown name, and that is exactly what this does (the port's no-exceptions
// policy turns it into the fatal Java exception).
Heap::Type Heap::typeValueOf(const spd::String& name) {
	const char* const* const names = typeNames();
	for (int i = 0; i < 8; i++) {
		if (name.equals(names[i])) {
			return static_cast<Type>(i);
		}
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "No enum constant %s.%s", kName, name.c_str());
}

const char* const* Heap::typeNames() {
	return TYPE_NAMES;
}

// ---------------------------------------------------------------------------
// Contents
// ---------------------------------------------------------------------------

// Java (:84-116).
void Heap::open(actors::hero::Hero* hero) {
	(void)hero;
	switch (type) {
	case Type::TOMB:
		unportedMethod("Heap::open(TOMB)", "Wraith::spawnAround");
	case Type::REMAINS:
	case Type::SKELETON:
		unportedMethod("Heap::open(REMAINS/SKELETON)", "CellEmitter and Speck");
	default:
		break;
	}

	if (haunted) {
		unportedMethod("Heap::open(haunted)", "Wraith, Hero and Sample");
	}

	type = Type::HEAP;
	// Java always calls RingOfWealth.tryForBonusDrop(hero, 1) here, even when
	// it returns nothing; RingOfWealth is not ported, so this always aborts.
	unportedMethod("Heap::open(bonus drop)", "RingOfWealth and ItemSprite");
}

// Java (:118-127).
Heap& Heap::setHauntedIfCursed() {
	for (const spd::Ref<Item>& item : items) {
		if (item->cursed) {
			haunted = true;
			item->cursedKnown = true;
			break;
		}
	}
	return *this;
}

// Java (:129-131).
int Heap::size() const {
	return items.size();
}

// Java (:133-147).
spd::Ref<Item> Heap::pickUp() {
	if (items.isEmpty()) {
		destroy();
		return nullptr;
	}
	const spd::Ref<Item> item = items.removeFirst();
	if (items.isEmpty()) {
		destroy();
	} else if (sprite != nullptr) {
		unportedMethod("Heap::pickUp(sprite.view)", "ItemSprite");
	}
	return item;
}

// Java (:149-151). LinkedList.peek() is null on empty; the port's Ref is.
spd::Ref<Item> Heap::peek() const {
	return items.peek();
}

// Java (:153-188).
void Heap::drop(spd::Ref<Item> item) {
	hidden = false;

	if (item->stackable && type != Type::FOR_SALE) {
		for (const spd::Ref<Item>& i : items) {
			if (i->isSimilar(*item)) {
				// Java: item = i.merge(item). Every Java merge() override
				// (Item, MissileWeapon, TippedDart, Dewdrop) returns `this`,
				// so assigning the receiver i is exact; a future override
				// returning another object would need a Ref to it.
				i->merge(*item);
				item = i;
				break;
			}
		}
		items.remove(item);
	}

	// Certain items always go on the bottom of a heap if possible.
	if (item->dropsDownHeap && type != Type::FOR_SALE) {
		items.add(item);
	// Lost backpack must always be on top of a heap.
	} else if (peek() != nullptr && peek()->isInstanceOf(LOST_BACKPACK)) {
		items.add(1, item);
	} else {
		items.addFirst(item);
	}

	if (sprite != nullptr) {
		unportedMethod("Heap::drop(sprite.view)", "ItemSprite");
	}

	// Java: TippedDart.lostDarts > 0 -> drop a fresh Dart stack. The
	// counter lives in TippedDart (unported) and is injected through the
	// seam; a non-zero value needs Dart, which is also unported.
	if (g_lostDarts() > 0) {
		unportedMethod("Heap::drop(lost darts)", "TippedDart and Dart");
	}
}

// Java (:190-203).
void Heap::replace(spd::Ref<Item> a, spd::Ref<Item> b) {
	hidden = false;
	const int index = items.indexOf(a);
	if (index != -1) {
		items.remove(index);
		for (const spd::Ref<Item>& i : items) {
			if (i->isSimilar(*b)) {
				i->merge(*b);
				return;
			}
		}
		items.add(index, b);
	}
}

// Java (:205-213).
void Heap::remove(spd::Ref<Item> a) {
	hidden = false;
	items.remove(a);
	if (items.isEmpty()) {
		destroy();
	} else if (sprite != nullptr) {
		unportedMethod("Heap::remove(sprite.view)", "ItemSprite");
	}
}

// Java (:215-264).
void Heap::burn() {
	hidden = false;

	if (type != Type::HEAP) {
		return;
	}

	bool burnt = false;
	bool evaporated = false;

	for (const spd::Ref<Item>& item : items.toArray()) {
		if (item->isInstanceOf(SCROLL) && !item->unique) {
			items.remove(item);
			burnt = true;
			unportedMethod("Heap::burn(Scroll)", "Scroll");
		} else if (item->isInstanceOf(DEWDROP)) {
			items.remove(item);
			evaporated = true;
			unportedMethod("Heap::burn(Dewdrop)", "Dewdrop");
		} else if (item->isInstanceOf(MYSTERY_MEAT) ||
		           item->isInstanceOf(FROZEN_CARPACCIO)) {
			unportedMethod("Heap::burn(food)", "ChargrilledMeat");
		} else if (item->isInstanceOf(BOMB)) {
			items.remove(item);
			unportedMethod("Heap::burn(Bomb)", "Bomb");
		}
	}

	if (burnt || evaporated) {
		if (Dungeon::level != nullptr && Dungeon::level->heroFOV[pos]) {
			if (burnt) {
				burnFX(pos);
			} else {
				evaporateFX(pos);
			}
		}
		if (isEmpty()) {
			destroy();
		} else if (sprite != nullptr) {
			unportedMethod("Heap::burn(sprite.view)", "ItemSprite");
		}
	}
}

// Java (:266-319).
void Heap::explode() {
	hidden = false;

	// Breaks open most standard containers, mimics die.
	if (type == Type::CHEST || type == Type::SKELETON) {
		type = Type::HEAP;
		unportedMethod("Heap::explode(chest)", "ItemSprite");
	}

	if (type != Type::HEAP) {
		return;
	}

	for (const spd::Ref<Item>& item : items.toArray()) {
		// Unique items and equipment aren't affected by explosions.
		if (item->unique || item->isUpgradable() ||
		    item->isInstanceOf(EQUIPABLE_ITEM)) {
			continue;
		}

		if (item->isInstanceOf(POTION)) {
			items.remove(item);
			unportedMethod("Heap::explode(Potion)", "Potion::shatter");
		} else if (item->isInstanceOf(HONEYPOT_SHATTERED_POT)) {
			items.remove(item);
			unportedMethod("Heap::explode(ShatteredPot)", "Honeypot.ShatteredPot");
		} else if (item->isInstanceOf(BOMB)) {
			items.remove(item);
			unportedMethod("Heap::explode(Bomb)", "Bomb");
		} else {
			items.remove(item);
		}
	}

	if (isEmpty()) {
		destroy();
	} else if (sprite != nullptr) {
		unportedMethod("Heap::explode(sprite.view)", "ItemSprite");
	}
}

// Java (:321-348).
void Heap::freeze() {
	if (type != Type::HEAP) {
		return;
	}

	bool frozen = false;
	for (const spd::Ref<Item>& item : items.toArray()) {
		if (item->isInstanceOf(MYSTERY_MEAT)) {
			unportedMethod("Heap::freeze(MysteryMeat)", "FrozenCarpaccio");
		} else if (item->isInstanceOf(POTION) && !item->unique) {
			items.remove(item);
			frozen = true;
			unportedMethod("Heap::freeze(Potion)", "Potion::shatter");
		} else if (item->isInstanceOf(BOMB)) {
			unportedMethod("Heap::freeze(Bomb fuse)", "Bomb");
		}
	}

	if (frozen) {
		if (isEmpty()) {
			destroy();
		} else if (sprite != nullptr) {
			unportedMethod("Heap::freeze(sprite.view)", "ItemSprite");
		}
	}
}

// Java (:350-357).
void Heap::burnFX(int32_t pos) {
	(void)pos;
	unportedMethod("Heap::burnFX", "CellEmitter, ElmoParticle and Sample");
}

void Heap::evaporateFX(int32_t pos) {
	(void)pos;
	unportedMethod("Heap::evaporateFX", "CellEmitter and Speck");
}

// Java (:359-361).
bool Heap::isEmpty() const {
	return items.isEmpty();
}

// Java (:363-369).
void Heap::destroy() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Heap::destroy: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heaps.remove, Heap.java:364)");
	}
	Dungeon::level->heaps.remove(pos);
	if (sprite != nullptr) {
		unportedMethod("Heap::destroy(sprite.kill)", "ItemSprite");
	}
	items.clear();
}

// ---------------------------------------------------------------------------
// Messages (:371-419).
// ---------------------------------------------------------------------------

// Java (:371-395).
spd::String Heap::title() {
	switch (type) {
	case Type::FOR_SALE: {
		const spd::Ref<Item> i = peek();
		if (i == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "Heap::title: empty FOR_SALE heap");
		}
		if (size() == 1) {
			unportedMethod("Heap::title(FOR_SALE)", "Shopkeeper::sellPrice");
		}
		return i->title();
	}
	case Type::CHEST:
		return messages::Messages::get(messageClass(), "chest");
	case Type::LOCKED_CHEST:
		return messages::Messages::get(messageClass(), "locked_chest");
	case Type::CRYSTAL_CHEST:
		return messages::Messages::get(messageClass(), "crystal_chest");
	case Type::TOMB:
		return messages::Messages::get(messageClass(), "tomb");
	case Type::SKELETON:
		return messages::Messages::get(messageClass(), "skeleton");
	case Type::REMAINS:
		return messages::Messages::get(messageClass(), "remains");
	default: {
		const spd::Ref<Item> i = peek();
		if (i == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "Heap::title: empty heap");
		}
		return i->title();
	}
	}
}

// Java (:397-419).
spd::String Heap::info() {
	switch (type) {
	case Type::CHEST:
		return messages::Messages::get(messageClass(), "chest_desc");
	case Type::LOCKED_CHEST:
		return messages::Messages::get(messageClass(), "locked_chest_desc");
	case Type::CRYSTAL_CHEST:
		// Java classifies the top item as Artifact/Wand/Ring for the message.
		unportedMethod("Heap::info(CRYSTAL_CHEST)",
		               "Artifact, Wand and Ring classification");
	case Type::TOMB:
		return messages::Messages::get(messageClass(), "tomb_desc");
	case Type::SKELETON:
		return messages::Messages::get(messageClass(), "skeleton_desc");
	case Type::REMAINS:
		return messages::Messages::get(messageClass(), "remains_desc");
	default: {
		const spd::Ref<Item> i = peek();
		if (i == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "Heap::info: empty heap");
		}
		return i->info();
	}
	}
}

// ---------------------------------------------------------------------------
// Bundlable (:421-465).
// ---------------------------------------------------------------------------

// Java (:456-465).
void Heap::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(POS, pos);
	bundle.putBool(SEEN, seen);
	bundle.putEnum(TYPE, TYPE_NAMES, static_cast<int>(type));
	std::vector<spd::Bundlable*> itemsOut;
	itemsOut.reserve(static_cast<size_t>(items.size()));
	for (const spd::Ref<Item>& item : items) {
		itemsOut.push_back(item.get());
	}
	bundle.putCollection(ITEMS, itemsOut);
	bundle.putBool(HAUNTED, haunted);
	bundle.putBool(AUTO_EXPLORED, autoExplored);
	bundle.putBool(HIDDEN, hidden);
}

// Java (:429-454). getCollection() hands over OWNED raw pointers; each is
// adopted into a Ref immediately (the Char::restoreFromBundle pattern).
void Heap::restoreFromBundle(spd::Bundle& bundle) {
	pos = bundle.getInt(POS);
	seen = bundle.getBoolean(SEEN);
	type = typeValueOf(bundle.getString(TYPE));

	items = spd::LinkedList<spd::Ref<Item>>();
	for (spd::Bundlable* b : bundle.getCollection(ITEMS)) {
		if (b == nullptr) continue;  // Java's removeAll(singleton(null))
		const spd::Ref<Item> item(static_cast<Item*>(b));
		// Java prunes document pages the player already has or that no
		// longer exist, and a read Guidebook.
		if (item->isInstanceOf(DOCUMENT_PAGE) || item->isInstanceOf(GUIDEBOOK)) {
			unportedMethod("Heap::restoreFromBundle(journal pruning)",
			               "DocumentPage, Guidebook and Document");
		}
		items.add(item);
	}

	haunted = bundle.getBoolean(HAUNTED);
	autoExplored = bundle.getBoolean(AUTO_EXPLORED);
	hidden = bundle.getBoolean(HIDDEN);
}

const char* Heap::javaClassName() const {
	return kName;
}

// Java chain: Heap -> java.lang.Object.
const messages::MessageClass* Heap::messageClass() const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kHeapClass{kName, &kObjectClass};
	return &kHeapClass;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Heap", Heap);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
