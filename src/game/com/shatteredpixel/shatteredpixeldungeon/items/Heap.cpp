// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Heap
// (SPN v4.0.3), implementation. Heap.h owns the port's scope and stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/FrozenCarpaccio.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/DocumentPage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
// Each must be answered by that class's isInstanceOf chain (Item.h's
// -fno-rtti contract).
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
const char* const ARTIFACT =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const WAND =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const DOCUMENT_PAGE =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.DocumentPage";
const char* const GUIDEBOOK =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook";

// Java enum declaration order (:62-71).
const char* const TYPE_NAMES[] = {"HEAP",     "FOR_SALE", "CHEST",
                                  "LOCKED_CHEST", "CRYSTAL_CHEST",
                                  "TOMB",     "SKELETON", "REMAINS"};

// The class token Dungeon.fail(Wraith.class) needs: Wraith is Bundlable but
// the fail path only ever reads the name, exactly like Chasm's kChasmClass.
const spd::Class kWraithClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith", nullptr};

// Messages.get(Char.class, ...) chain (Object -> Actor -> Char) and
// Messages.get(Wraith.class, ...) chain (-> Mob -> Wraith). Char.cpp keeps its
// own copies file-local; these mirror them for the one haunted-death line.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	return &kCharClass;
}

const messages::MessageClass* wraithMessageClass() {
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		charMessageClass()};
	static const messages::MessageClass kWraithMsgClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith",
		&kMobClass};
	return &kWraithMsgClass;
}

[[noreturn]] void nullHero(const char* method) {
	spd::throwJavaException(
		"NullPointerException",
		"%s: hero is null (Java NPEs on the first hero use)", method);
}

}  // namespace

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
	switch (type) {
	case Type::TOMB:
		if (hero == nullptr) nullHero("Heap::open(TOMB)");
		// Wraith::spawnAround is ported; its spawnAt still refuses inside
		// Wraith for RatSkull/TormentedSpirit, which is Wraith's own site.
		actors::mobs::Wraith::spawnAround(hero->pos);
		break;
	case Type::REMAINS:
	case Type::SKELETON: {
		// Java: CellEmitter.center(pos).start(Speck.factory(Speck.RATTLE),
		//       0.1f, 3);
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::center(pos);
		// CellEmitter returns null with no GameScene; the headless port skips
		// the VFX (the CellEmitter.h caller contract).
		if (emitter != nullptr) {
			emitter->start(effects::Speck::factory(effects::Speck::RATTLE), 0.1f,
			               3);
		}
		break;
	}
	default:
		break;
	}

	if (haunted) {
		if (hero == nullptr) nullHero("Heap::open(haunted)");
		if (actors::mobs::Wraith::spawnAt(pos) == nullptr) {
			// Java: hero.sprite.emitter().burst(ShadowParticle.CURSE, 6);
			if (hero->sprite != nullptr) {
				watabou::noosa::particles::Emitter* const emitter =
					hero->sprite->emitter();
				if (emitter != nullptr) {
					emitter->burst(effects::particles::ShadowParticle::CURSE, 6);
				}
			}
			hero->damage(hero->HP / 2, actors::Char::DamageSource(kName));
			if (!hero->isAlive()) {
				// Java: Dungeon.fail(Wraith.class); GLog.n(
				//   Messages.capitalize(Messages.get(Char.class, "kill",
				//     Messages.get(Wraith.class, "name"))));
				Dungeon::fail(&kWraithClass);
				utils::GLog::n(messages::Messages::capitalize(
					messages::Messages::get(
						charMessageClass(), "kill",
						messages::Messages::get(wraithMessageClass(),
						                        "name"))));
			}
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::CURSED);
	}

	type = Type::HEAP;
	// Java: ArrayList<Item> bonus = RingOfWealth.tryForBonusDrop(hero, 1);
	// The port returns an empty list where Java returns null; both callers
	// test `bonus != null && !bonus.isEmpty()`.
	if (hero == nullptr) nullHero("Heap::open(bonus drop)");
	const spd::ArrayList<spd::Ref<Item>> bonus =
		rings::RingOfWealth::tryForBonusDrop(*hero, 1);
	if (!bonus.isEmpty()) {
		items.addAll(0, bonus);
		rings::RingOfWealth::showFlareForBonusDrop(sprite);
	}
	if (sprite != nullptr) {
		sprite->link();
		sprite->drop();
	}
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
		sprite->view(this).place(pos);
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
		sprite->view(this).place(pos);
	}

	// Java: if (TippedDart.lostDarts > 0) { Dart d = new Dart();
	//   d.quantity(TippedDart.lostDarts); TippedDart.lostDarts = 0; drop(d); }
	if (weapon::missiles::darts::TippedDart::lostDarts > 0) {
		const spd::Ref<weapon::missiles::darts::Dart> d =
			spd::makeRef<weapon::missiles::darts::Dart>();
		d->quantity(weapon::missiles::darts::TippedDart::lostDarts);
		weapon::missiles::darts::TippedDart::lostDarts = 0;
		drop(d);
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
		sprite->view(this).place(pos);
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
		} else if (item->isInstanceOf(DEWDROP)) {
			items.remove(item);
			evaporated = true;
		} else if (item->isInstanceOf(MYSTERY_MEAT) ||
		           item->isInstanceOf(FROZEN_CARPACCIO)) {
			// Java: replace(item, ChargrilledMeat.cook(item.quantity()));
			replace(item, food::ChargrilledMeat::cook(item->quantity()));
			burnt = true;
		} else if (item->isInstanceOf(BOMB)) {
			items.remove(item);
			bombs::Bomb& constBomb = static_cast<bombs::Bomb&>(*item);
			constBomb.explode(pos);
			if (constBomb.explodesDestructively()) {
				// stop processing the burning, it will be replaced by the
				// explosion.
				return;
			} else {
				burnt = true;
			}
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
			sprite->view(this).place(pos);
		}
	}
}

// Java (:266-319).
void Heap::explode() {
	hidden = false;

	// Breaks open most standard containers, mimics die.
	if (type == Type::CHEST || type == Type::SKELETON) {
		type = Type::HEAP;
		if (sprite != nullptr) {
			sprite->link();
			sprite->drop();
		}
		return;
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
			static_cast<potions::Potion&>(*item).shatter(pos);
		} else if (item->isInstanceOf(HONEYPOT_SHATTERED_POT)) {
			items.remove(item);
			static_cast<Honeypot::ShatteredPot&>(*item).destroyPot(pos);
		} else if (item->isInstanceOf(BOMB)) {
			items.remove(item);
			bombs::Bomb& constBomb = static_cast<bombs::Bomb&>(*item);
			constBomb.explode(pos);
			if (constBomb.explodesDestructively()) {
				// stop processing current explosion, it will be replaced by
				// the new one.
				return;
			}
		} else {
			items.remove(item);
		}
	}

	if (isEmpty()) {
		destroy();
	} else if (sprite != nullptr) {
		sprite->view(this).place(pos);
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
			// Java: replace(item, FrozenCarpaccio.cook((MysteryMeat)item)).
			replace(item, food::FrozenCarpaccio::cook(
				static_cast<food::MysteryMeat&>(*item)));
			frozen = true;
		} else if (item->isInstanceOf(POTION) && !item->unique) {
			items.remove(item);
			static_cast<potions::Potion&>(*item).shatter(pos);
			frozen = true;
		} else if (item->isInstanceOf(BOMB)) {
			bombs::Bomb& constBomb = static_cast<bombs::Bomb&>(*item);
			if (constBomb.fuse != nullptr) {
				frozen = frozen || constBomb.fuse->freeze();
			}
		}
	}

	if (frozen) {
		if (isEmpty()) {
			destroy();
		} else if (sprite != nullptr) {
			sprite->view(this).place(pos);
		}
	}
}

// Java (:350-357).
void Heap::burnFX(int32_t pos) {
	// Java: CellEmitter.get(pos).burst(ElmoParticle.FACTORY, 6);
	watabou::noosa::particles::Emitter* const emitter =
		effects::CellEmitter::get(pos);
	if (emitter != nullptr) {
		emitter->burst(effects::particles::ElmoParticle::FACTORY, 6);
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING);
	watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
}

void Heap::evaporateFX(int32_t pos) {
	// Java: CellEmitter.get(pos).burst(Speck.factory(Speck.STEAM), 5);
	watabou::noosa::particles::Emitter* const emitter =
		effects::CellEmitter::get(pos);
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::STEAM), 5);
	}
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
		sprite->kill();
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
			// Java: Messages.get(this, "for_sale", Shopkeeper.sellPrice(i),
			//       i.title()).
			return messages::Messages::get(
				messageClass(), "for_sale",
				actors::mobs::npcs::Shopkeeper::sellPrice(*i), i->title());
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
	case Type::CRYSTAL_CHEST: {
		// Java tests `peek() instanceof ...`; a null peek is false for both
		// and falls through to the ring message, exactly as here.
		const spd::Ref<Item> i = peek();
		if (i != nullptr && i->isInstanceOf(ARTIFACT)) {
			return messages::Messages::get(
				messageClass(), "crystal_chest_desc",
				messages::Messages::get(messageClass(), "artifact"));
		} else if (i->isInstanceOf(WAND)) {
			return messages::Messages::get(
				messageClass(), "crystal_chest_desc",
				messages::Messages::get(messageClass(), "wand"));
		} else {
			return messages::Messages::get(
				messageClass(), "crystal_chest_desc",
				messages::Messages::get(messageClass(), "ring"));
		}
	}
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
		// Java (:441-443): if (item instanceof DocumentPage
		//     && ( !((DocumentPage) item).document().pageNames().contains(
		//              ((DocumentPage) item).page())
		//       || ((DocumentPage) item).document().isPageFound(
		//              ((DocumentPage) item).page()))) items.remove(item);
		// Java removes document pages the player already has or that no
		// longer exist.
		if (item->isInstanceOf(DOCUMENT_PAGE)) {
			journal::DocumentPage* const page =
				static_cast<journal::DocumentPage*>(item.get());
			const journal::DocumentPage::Document::Type doc =
				page->document();
			if (!journal::DocumentPage::Document::pageNames(doc).contains(
			        page->page()) ||
			    journal::DocumentPage::Document::isPageFound(doc,
			                                                 page->page())) {
				continue;
			}
		}
		// Java: if (item instanceof Guidebook &&
		//       Document.ADVENTURERS_GUIDE.isPageRead(0)) items.remove(item);
		if (item->isInstanceOf(GUIDEBOOK) &&
		    spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::
		        Document::isPageRead(
		            spd::game::com::shatteredpixel::shatteredpixeldungeon::
		                journal::Document::ADVENTURERS_GUIDE,
		            0)) {
			continue;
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
