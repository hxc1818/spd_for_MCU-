// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Item
// (SPN v4.0.3), implementation. Item.h owns the port's scope, the field-name
// map and the stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

#include <cstring>
#include <map>
#include <optional>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
// Java's `Dungeon.hero.buff( Degrade.class )` in buffedLvl(): Char::buff takes
// the exact binary class name (-fno-rtti).
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
// Java's `item instanceof Bag` in collect().
const char* const kBagName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
// Java's class tests in cast() (the -fno-rtti exact-name form).
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kImprovisedProjectileCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ImprovisedProjectileCooldown";
const char* const kLethalMomentumTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalMomentumTracker";

// Java (:63-64): protected static final String TXT_TO_STRING_LVL / _X.
// Only used by title(); file-local is enough.
const char* const TXT_TO_STRING_LVL = "%s %+d";
const char* const TXT_TO_STRING_X = "%s x%d";

// Java (:580-587) save keys, private in Java.
const char* const QUANTITY = "quantity";
const char* const LEVEL = "level";
const char* const LEVEL_KNOWN = "levelKnown";
const char* const CURSED = "cursed";
const char* const CURSED_KNOWN = "cursedKnown";
const char* const QUICKSLOT = "quickslotpos";
const char* const KEPT_LOST = "kept_lost";
const char* const CUSTOM_NOTE_ID = "custom_note_id";

}  // namespace

// ---------------------------------------------------------------------------
// Loud refusal, shared by the whole item foundation.
// ---------------------------------------------------------------------------
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported",
		method, dependency);
}

// Static state, Java (:708-709).
actors::hero::Hero* Item::curUser = nullptr;
spd::Ref<Item> Item::curItem;

// ---------------------------------------------------------------------------
// Actions (:110-188).
// ---------------------------------------------------------------------------

// Java (:110-115): DROP then THROW; the Hero parameter is unused here.
spd::ArrayList<spd::String> Item::actions(actors::hero::Hero* hero) {
	(void)hero;
	spd::ArrayList<spd::String> actions;
	actions.add(spd::String(AC_DROP));
	actions.add(spd::String(AC_THROW));
	return actions;
}

// Java (:117-119): Messages.get(this, "ac_" + action).
spd::String Item::actionName(const spd::String& action,
                             actors::hero::Hero* hero) {
	(void)hero;
	return messages::Messages::get(messageClass(), "ac_" + action);
}

// Java (:121-123): final in Java.
bool Item::doPickUp(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::doPickUp(Hero) with a null hero (Java NPE'd at hero.pos, "
			"Item.java:122)");
	}
	return doPickUp(hero, hero->pos);
}

// Java (:125-136).
bool Item::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::doPickUp(Hero,int) with a null hero (Java NPE'd at "
			"hero.belongings, Item.java:126)");
	}
	if (collect(&hero->belongings.backpack)) {
		// TODO(Wave 54 lane A): GameScene::pickUp(this, pos) -- the toolbar's
		// pickup animation (GameScene.java:1282-1284) is UI-only; the headless
		// core has no scene state to update.
		watabou::noosa::Sample::instance().play(Assets::Sounds::ITEM);
		hero->spendAndNext(pickupDelay());
		return true;
	}
	return false;
}

// Java (:138-142).
void Item::doDrop(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::doDrop with a null hero (Java NPE'd at hero.spendAndNext, "
			"Item.java:139)");
	}
	hero->spendAndNext(TIME_TO_DROP);
	const int32_t pos = hero->pos;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::doDrop: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.drop, Item.java:141)");
	}
	const spd::Ref<Heap> heap =
		Dungeon::level->drop(detachAll(&hero->belongings.backpack), pos);
	// Java: .sprite.drop(pos). The heap sprite is the UI layer; like every
	// other sprite call it is skipped when absent (Char::sprite policy).
	if (heap->sprite != nullptr) {
		heap->sprite->drop(pos);
	}
}

// Java (:145-147).
void Item::reset() {
	keptThoughLostInvent = false;
}

// Java (:149-151).
bool Item::keptThroughLostInventory() const {
	return keptThoughLostInvent;
}

// Java (:715-726): the anonymous CellSelector.Listener installed by
// doThrow(). It is nested in Item so it reads curUser/curItem exactly like
// Java's anonymous inner class (the ArmorAbility::UseListener pattern; the
// header only declares it).
class Item::Thrower : public scenes::CellSelector::Listener {
public:
	// Java: public void onSelect( Integer target ) {
	//             if (target != null) curItem.cast( curUser, target ); }
	// nullopt is Java's null: the cancel signal is ignored.
	void onSelect(std::optional<int32_t> target) override {
		if (!target.has_value()) {
			return;
		}
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Item.thrower.onSelect: curItem is null (Java NPE'd at "
				"curItem.cast, Item.java:719)");
		}
		curItem->cast(curUser, *target);
	}

	// Java: public String prompt() { return Messages.get(Item.class,
	// "prompt"); }
	std::string prompt() override {
		return messages::Messages::get(staticMessageClass(), "prompt").str();
	}
};

// Java (:715): protected static CellSelector.Listener thrower = new ...;
spd::Ref<scenes::CellSelector::Listener> Item::thrower =
	spd::makeRef<Thrower>();

// Java (:153-155): GameScene.selectCell(thrower).
void Item::doThrow(actors::hero::Hero* hero) {
	(void)hero;
	scenes::GameScene::selectCell(thrower);
}

// Java (:157-176). GameScene.cancel() resets the held keys and any pending
// selection; curUser/curItem are set exactly like Java's. Both branches gate
// on `hero.belongings.backpack.contains(this) || isEquipped(hero)` -- a null
// hero is Java's NPE at hero.belongings, and the error is only raised inside a
// DROP/THROW branch, so any other action with a null hero still falls through.
void Item::execute(actors::hero::Hero* hero, const spd::String& action) {
	scenes::GameScene::cancel();
	curUser = hero;
	curItem = selfRef();

	if (action.equals(AC_DROP)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Item::execute(DROP): hero is null (Java NPE'd at "
				"hero.belongings, Item.java:165)");
		}
		if (hero->belongings.backpack.contains(this) || isEquipped(hero)) {
			doDrop(hero);
		}
	} else if (action.equals(AC_THROW)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Item::execute(THROW): hero is null (Java NPE'd at "
				"hero.belongings, Item.java:171)");
		}
		if (hero->belongings.backpack.contains(this) || isEquipped(hero)) {
			doThrow(hero);
		}
	}
}

// Java (:179-181).
spd::String Item::defaultAction() {
	return defaultAction_;
}

// Java (:183-188). The empty string is the port's null (see Item.h).
void Item::execute(actors::hero::Hero* hero) {
	const spd::String action = defaultAction();
	if (!action.empty()) {
		execute(hero, action);
	}
}

// Java (:190-195). The drop itself reaches the ported Level::drop; only the
// heap/sprite half is UI (refused below when a sprite exists).
void Item::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.drop, Item.java:191)");
	}
	const spd::Ref<Heap> heap = Dungeon::level->drop(selfRef(), cell);
	if (!heap->isEmpty() && heap->sprite != nullptr) {
		unportedMethod("Item::onThrow(heap.sprite.drop)", "ItemSprite");
	}
}

// Java (:197-204): merge quantities when the classes are equal.
Item& Item::merge(Item& other) {
	if (isSimilar(other)) {
		quantity_ += other.quantity_;
		other.quantity_ = 0;
	}
	return *this;
}

namespace {

// Java: Catalog.setSeen(getClass()) and Statistics.itemTypesDiscovered.add
// (getClass()). With -fno-rtti a Java Class object is the registry entry for
// the runtime binary name (Item::identify does the same). A missing entry can
// only mean the registry was cleared, so it is reported, not dereferenced.
void recordItemTypeSeen(const Item& item, const char* where) {
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	if (cls == nullptr) {
		spd::javaLog("%s: no C++ class registered for %s", where,
		             item.javaClassName());
		return;
	}
	journal::Catalog::setSeen(cls);
	Statistics::itemTypesDiscovered.add(cls);
}

// The anonymous Actor's JVM binary name (the Java source has none; the port's
// -fno-rtti identity convention gives every anonymous class its Java spelling).
const char* const kLostDartActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item$1";

// Java's anonymous Actor inside collect() (:249-257): a picked-up tipped dart
// returns the lost plain darts to the floor after the pickup has finished,
// because the heap cannot be touched during pickup. The Java instance
// initializer sets actPriority = VFX_PRIO; Actor::remove(this) becomes remove()
// on the Ref the scheduler holds (Actor has no shared_from_this, so the Ref is
// stashed by the caller, the Swiftthistle PressActor pattern).
class LostDartReturnActor : public actors::Actor {
public:
	explicit LostDartReturnActor(spd::Ref<weapon::missiles::darts::Dart> dart)
	    : dart_(dart) {
		actPriority_ = VFX_PRIO;
	}

	const char* javaClassName() const override { return kLostDartActorName; }

	spd::Ref<actors::Actor> self_;

protected:
	bool act() override {
		if (Dungeon::level == nullptr || Dungeon::hero == nullptr) {
			// Java NPEs at Dungeon.level.drop / Dungeon.hero.pos.
			spd::throwJavaException(
				"NullPointerException",
				"Item::collect lost-dart actor: Dungeon.level or Dungeon.hero "
				"is null");
		}
		const spd::Ref<Heap> heap =
			Dungeon::level->drop(dart_, Dungeon::hero->pos);
		if (!heap->isEmpty() && heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		actors::Actor::remove(self_);
		self_ = nullptr;
		return true;
	}

private:
	spd::Ref<weapon::missiles::darts::Dart> dart_;
};

}  // namespace

// Java (:206-280). The container walk, the stacking merge and the sorted
// insertion are real, and every Catalog/Statistics/TippedDart hook runs at its
// Java call site. Badges::validateItemLevelAquired, Talent::onItemCollected,
// Catalog::setSeen, Statistics::itemTypesDiscovered and the Dart return are
// all ported.
bool Item::collect(bags::Bag* container) {
	if (quantity_ <= 0) {
		return true;
	}
	if (container == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::collect(null): Java NPE'd at container.items "
			"(Item.java:212)");
	}

	spd::ArrayList<spd::Ref<Item>>& items = container->items;
	const spd::Ref<Item> self = selfRef();

	// Java: items.contains(this) -- ArrayList.contains is equals(), and Item
	// does not override equals, so this is reference identity.
	if (items.contains(self)) {
		return true;
	}

	for (const spd::Ref<Item>& item : items.toArray()) {
		if (item->isInstanceOf(kBagName)) {
			bags::Bag* const bag = static_cast<bags::Bag*>(item.get());
			if (bag->canHold(this)) {
				if (collect(bag)) {
					return true;
				}
			}
		}
	}

	if (!container->canHold(this)) {
		return false;
	}

	if (stackable) {
		for (const spd::Ref<Item>& item : items) {
			if (isSimilar(*item)) {
				item->merge(*this);
				item->updateQuickslot();
				if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
					Badges::validateItemLevelAquired(*this);
					actors::hero::talent::onItemCollected(*Dungeon::hero,
					                                      *item);
					if (isIdentified()) {
						recordItemTypeSeen(*this, "Item::collect");
					}
				}
				if (weapon::missiles::darts::TippedDart::lostDarts > 0) {
					const spd::Ref<weapon::missiles::darts::Dart> d =
						spd::makeRef<weapon::missiles::darts::Dart>();
					d->quantity(
						weapon::missiles::darts::TippedDart::lostDarts);
					weapon::missiles::darts::TippedDart::lostDarts = 0;
					// Weapon::collect(Bag) hides the no-arg Item::collect in
					// C++ name lookup (Java keeps both overloads), so the
					// Dart is collected through its Item interface.
					if (!static_cast<Item&>(*d).collect()) {
						const spd::Ref<LostDartReturnActor> returner =
							spd::makeRef<LostDartReturnActor>(d);
						returner->self_ = returner;
						actors::Actor::add(returner);
					}
				}
				return true;
			}
		}
	}

	if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
		Badges::validateItemLevelAquired(*this);
		actors::hero::talent::onItemCollected(*Dungeon::hero, *this);
		if (isIdentified()) {
			recordItemTypeSeen(*this, "Item::collect");
		}
	}

	items.add(self);
	Dungeon::quickslot.replacePlaceholder(self);
	items.sort([](const spd::Ref<Item>& lhs, const spd::Ref<Item>& rhs) {
		return itemComparator(*lhs, *rhs);
	});
	updateQuickslot();
	return true;
}

// Java (:282-284).
bool Item::collect() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::collect(): Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, Item.java:283)");
	}
	return collect(&Dungeon::hero->belongings.backpack);
}

// Java (:286-306). Reflection.newInstance(getClass()) is the registry lookup;
// the Bundle copy is the Java store/restore pair verbatim.
spd::Ref<Item> Item::split(int32_t amount) {
	if (amount <= 0 || amount >= quantity()) {
		return nullptr;
	}
	spd::Bundlable* const raw = spd::newInstance(javaClassName());
	if (raw == nullptr) {
		return nullptr;
	}
	const spd::Ref<Item> splitItem(static_cast<Item*>(raw));

	spd::Bundle copy;
	storeInBundle(copy);
	splitItem->restoreFromBundle(copy);
	splitItem->quantity(amount);
	quantity_ -= amount;

	return splitItem;
}

// Java (:308-317), same mechanism.
spd::Ref<Item> Item::duplicate() {
	spd::Bundlable* const raw = spd::newInstance(javaClassName());
	if (raw == nullptr) {
		return nullptr;
	}
	const spd::Ref<Item> dupe(static_cast<Item*>(raw));

	spd::Bundle copy;
	storeInBundle(copy);
	dupe->restoreFromBundle(copy);
	return dupe;
}

// Java (:319-343). The stackable placeholder conversion is the ported
// QuickSlot::convertToPlaceholder(); detachAll() then clears the item itself
// (the slot already holds the placeholder, so it survives) and updates the
// displays.
spd::Ref<Item> Item::detach(bags::Bag* container) {
	if (quantity_ <= 0) {
		return nullptr;
	}
	if (quantity_ == 1) {
		if (stackable) {
			// Java: Dungeon.quickslot.convertToPlaceholder(this).
			Dungeon::quickslot.convertToPlaceholder(selfRef());
		}
		return detachAll(container);
	}
	const spd::Ref<Item> detached = split(1);
	updateQuickslot();
	if (detached != nullptr) detached->onDetach();
	return detached;
}

// Java (:345-365).
spd::Ref<Item> Item::detachAll(bags::Bag* container) {
	const spd::Ref<Item> self = selfRef();
	Dungeon::quickslot.clearItem(self);

	if (container == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::detachAll(null): Java NPE'd at container.items");
	}

	// Indexed walk: Java removes from container.items and returns at once, so
	// no iterator is ever advanced past the removal.
	for (int32_t i = 0; i < container->items.size(); i++) {
		const spd::Ref<Item> item = container->items.get(i);
		if (item == self) {
			container->items.remove(self);
			item->onDetach();
			// try to put more items into the bag as it now has free space
			container->grabItems();
			updateQuickslot();
			return self;
		} else if (item->isInstanceOf(kBagName)) {
			bags::Bag* const bag = static_cast<bags::Bag*>(item.get());
			if (bag->contains(self.get())) {
				return detachAll(bag);
			}
		}
	}

	updateQuickslot();
	return self;
}

// Java (:367-369): getClass() == item.getClass(), i.e. no RTTI needed -- the
// JVM binary name is the class identity.
bool Item::isSimilar(const Item& item) const {
	return std::strcmp(javaClassName(), item.javaClassName()) == 0;
}

// Java (:371).
void Item::onDetach() {}

// Java (:373-376).
int Item::trueLevel() const {
	return level_;
}

// Java (:378-381).
int Item::level() const {
	return level_;
}

// Java (:383-393): only the hero can be affected by Degradation. The exact
// condition is `hero.buff(Degrade.class) != null && (isEquipped(hero) ||
// hero.belongings.contains(this))`; like Java's &&, the equipped/contained
// checks only run while the Degrade buff is attached.
int Item::buffedLvl() {
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kDegrade) != nullptr &&
	    (isEquipped(Dungeon::hero.get()) ||
	     Dungeon::hero->belongings.contains(this))) {
		return actors::buffs::Degrade::reduceLevel(level());
	}
	return level();
}

// Java (:395-401).
Item& Item::level(int32_t value) {
	level_ = value;
	updateQuickslot();
	return *this;
}

// Java (:403-410).
Item& Item::upgrade() {
	level_++;
	updateQuickslot();
	return *this;
}

// Java (:412-418): final in Java; calls the virtual upgrade() n times.
Item& Item::upgrade(int32_t n) {
	for (int32_t i = 0; i < n; i++) {
		upgrade();
	}
	return *this;
}

// Java (:420-433).
Item& Item::degrade() {
	level_--;
	return *this;
}

Item& Item::degrade(int32_t n) {
	for (int32_t i = 0; i < n; i++) {
		degrade();
	}
	return *this;
}

// Java (:435-445).
int Item::visiblyUpgraded() {
	return levelKnown ? level() : 0;
}

int Item::buffedVisiblyUpgraded() {
	return levelKnown ? buffedLvl() : 0;
}

bool Item::visiblyCursed() {
	return cursed && cursedKnown;
}

// Java (:447-457).
bool Item::isUpgradable() {
	return true;
}

bool Item::isIdentified() {
	return levelKnown && cursedKnown;
}

bool Item::isEquipped(actors::hero::Hero* hero) {
	(void)hero;
	return false;
}

// Java (:459-475).
Item& Item::identify() {
	return identify(true);
}

Item& Item::identify(bool byHero) {
	if (byHero && Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
		// Java: Catalog.setSeen(getClass()) and
		// Statistics.itemTypesDiscovered.add(getClass()). A Java Class object
		// is the registry entry in this port (-fno-rtti); an entry can only be
		// missing for a class the registry no longer holds (the real build
		// registers every game class), so the lookup is guarded like
		// Ring::setKnown's.
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls == nullptr) {
			spd::javaLog(
				"Item::identify: no C++ class registered for %s",
				javaClassName());
		} else {
			journal::Catalog::setSeen(cls);
			Statistics::itemTypesDiscovered.add(cls);
		}
	}
	levelKnown = true;
	cursedKnown = true;
	updateQuickslot();
	return *this;
}

// Java (:477-479).
void Item::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	(void)levelPercent;
	(void)hero;
}

// Java (:481-483): hero.sprite.emitter().burst( Speck.factory( Speck.EVOKE ), 5 ).
// The emitter burst is real (Speck::factory and Emitter::burst are ported); a
// headless hero has no sprite or no active scene's emitter, which is skipped
// like every other sprite-only effect (Item::onThrow's policy).
void Item::evoke(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::evoke: hero is null (Java NPE'd at hero.sprite, "
			"Item.java:482)");
	}
	if (hero->sprite == nullptr) {
		return;
	}
	watabou::noosa::particles::Emitter* const emitter =
		hero->sprite->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::EVOKE), 5);
	}
}

// Java (:103-108).
int Item::itemComparator(const Item& lhs, const Item& rhs) {
	// Generator::order only reads the item (isInstanceOf/image); Java's
	// signature takes a mutable reference because everything is a reference
	// there.
	return Generator::order(const_cast<Item&>(lhs)) -
	       Generator::order(const_cast<Item&>(rhs));
}

// Java (:485-497).
spd::String Item::title() {
	spd::String title = name();
	if (visiblyUpgraded() != 0) {
		title = messages::Messages::format(TXT_TO_STRING_LVL, title,
		                                   visiblyUpgraded());
	}
	if (quantity_ > 1) {
		title = messages::Messages::format(TXT_TO_STRING_X, title, quantity_);
	}
	return title;
}

// Java (:499-505).
spd::String Item::name() {
	return trueName();
}

spd::String Item::trueName() const {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:507-509).
int32_t Item::image() const {
	return image_;
}

// PORT ADDITION, see Item.h: the write half of Java's public image field.
void Item::setImage(int32_t image) {
	image_ = image;
}

// ---------------------------------------------------------------------------
// Glowing (:511-513 and the item-class overrides).
// ---------------------------------------------------------------------------
// Java declares glowing() on Item (returning null) and overrides it across the
// item tree. This lane owns only items/Item.cpp, so the overrides whose colour
// is decided by state this file can reach are ported here as a class-name
// table -- the same shape as Mob.cpp's sprite registry, with isInstanceOf() as
// the -fno-rtti class identity (a subclass inherits the Java override through
// its isInstanceOf chain).
//
// PORTED OVERRIDES
//   * Embers (:45-48)            Glowing(0x660000, 3f), always.
//   * VaultBeacon (:51-58)       Glowing(0xFFFFFF), always.
//   * Ankh (:109-114)            Glowing(0xFFFFCC) while blessed.
//   * Bomb (:238-241)            Glowing(0xFF0000, 0.6f) while the fuse is lit.
//   * Wand (:571-575)            Glowing(0xFFFFFF, 1/resinBonus) with resin.
//
// REMAINING OVERRIDES (their owning files still document them as not ported;
// each needs state or a nested type this lane does not own):
//   * Weapon (:507-515) and Armor (:783-791): the holy buff, or
//     enchantment.glowing() / glyph.glowing() -- Weapon::Enchantment and
//     Armor::Glyph do not declare glowing() in C++ yet.
//   * BrokenSeal (:100-103): glyph.glowing().
//   * SandalsOfNature (:182-189): the current seed effect.
//   * Blandfruit (:235-237): the cooked potion's glow field.
//   * BeaconOfReturning (:242-250): hero belongings and BeaconTracker.
//   * SummonElemental (:136-144): the summon class.
//   * ReclaimTrap (:118-124): the reclaimed trap's colour index.
//   * HolyLance's missile VFX (:163-165).

namespace {

using ItemGlow = sprites::ItemSprite::Glowing;

const char* const kGlowAnkhName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
const char* const kGlowBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kGlowEmbersName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers";
const char* const kGlowVaultBeaconName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.VaultBeacon";
const char* const kGlowWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// Java keeps these in static fields on their classes; the registry owns one
// for the process lifetime, which matches the borrow policy Item.h documents.
const ItemGlow kAnkhGlow(0xFFFFCC);           // Ankh.java:41 WHITE
const ItemGlow kBombFuseGlow(0xFF0000, 0.6f); // Bomb.java:238-241
const ItemGlow kEmbersGlow(0x660000, 3.0f);   // Embers.java:45-48
const ItemGlow kVaultBeaconGlow(0xFFFFFF);    // VaultBeacon.java:50

// Wand.java:571-575 returns a NEW Glowing per call because the period is
// 1/resinBonus. Cache one per resin value so equal wands share a stable
// pointer; std::map nodes never move. The map is deliberately never destroyed
// (the Mob.cpp spritePool precedent: items can outlive static teardown).
std::map<int32_t, ItemGlow>& wandGlowCache() {
	static std::map<int32_t, ItemGlow>* cache =
		new std::map<int32_t, ItemGlow>();
	return *cache;
}

const ItemGlow* wandResinGlow(int32_t resinBonus) {
	std::map<int32_t, ItemGlow>& cache = wandGlowCache();
	const auto entry = cache.find(resinBonus);
	if (entry != cache.end()) return &entry->second;
	return &cache
	            .emplace(resinBonus,
	                     ItemGlow(0xFFFFFF,
	                              1.0f / static_cast<float>(resinBonus)))
	            .first->second;
}

}  // namespace

// Java (:511-513) plus the overrides listed above.
const sprites::ItemSprite::Glowing* Item::glowing() const {
	if (isInstanceOf(kGlowEmbersName)) return &kEmbersGlow;
	if (isInstanceOf(kGlowVaultBeaconName)) return &kVaultBeaconGlow;
	if (isInstanceOf(kGlowAnkhName)) {
		return static_cast<const Ankh&>(*this).isBlessed() ? &kAnkhGlow
		                                                   : nullptr;
	}
	if (isInstanceOf(kGlowBombName)) {
		return static_cast<const bombs::Bomb&>(*this).fuse != nullptr
		           ? &kBombFuseGlow
		           : nullptr;
	}
	if (isInstanceOf(kGlowWandName)) {
		const int32_t resin = static_cast<const wands::Wand&>(*this).resinBonus;
		return resin == 0 ? nullptr : wandResinGlow(resin);
	}
	return nullptr;
}

// Java (:515): public Emitter emitter() { return null; } -- the base item emits
// nothing; subclasses override. See Item.h for the ItemSprite attach seam.
watabou::noosa::particles::Emitter* Item::emitter() {
	return nullptr;
}

// Java (:517-538). A custom note from the journal is shown above the item's
// description; a live hero only gates the lookup, exactly like Java (no hero,
// no note). Notes IS ported, so the whole body runs.
spd::String Item::info() {
	if (Dungeon::hero != nullptr) {
		// Java: Notes.CustomRecord note =
		//           Notes.findCustomRecord( customNoteID );
		spd::Ref<journal::Notes::CustomRecord> note =
			journal::Notes::findCustomRecord(customNoteID);
		if (note != nullptr) {
			// Java swaps '_' (0x5F) with the low macron (0x2CD) so the note
			// title cannot toggle the item window's highlighting.
			return messages::Messages::get(
			           messageClass(), "custom_note",
			           note->title().replace('_', static_cast<jchar>(0x2CD))) +
			       "\n\n" + desc();
		}
		// Java: note = Notes.findCustomRecord( getClass() ). No RTTI: the
		// registry entry for the runtime class name is the Class object.
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			note = journal::Notes::findCustomRecord(cls);
			if (note != nullptr) {
				return messages::Messages::get(
				           messageClass(), "custom_note_type",
				           note->title().replace(
				               '_', static_cast<jchar>(0x2CD))) +
				       "\n\n" + desc();
			}
		}
	}
	return desc();
}

// Java (:536-538).
spd::String Item::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

// Java (:540-547).
int Item::quantity() const {
	return quantity_;
}

Item& Item::quantity(int32_t value) {
	quantity_ = value;
	return *this;
}

// Java (:549-557).
int Item::value() {
	return 0;
}

int Item::energyVal() {
	return 0;
}

// Java (:559-566). `virtual` is a C++ keyword; the method is virtualItem().
spd::Ref<Item> Item::virtualItem() {
	spd::Bundlable* const raw = spd::newInstance(javaClassName());
	if (raw == nullptr) return nullptr;
	const spd::Ref<Item> item(static_cast<Item*>(raw));
	item->quantity_ = 0;
	item->level_ = level_;
	return item;
}

// Java (:568-570).
Item& Item::random() {
	return *this;
}

// Java (:572-574): null when quantity == 1; the empty string here.
spd::String Item::status() {
	return quantity_ != 1 ? spd::String(std::to_string(quantity_))
	                     : spd::String();
}

// Java (:576-578): the displays (quickslot bar, inventory pane, maybe the
// action tag) are refreshed by GameScene::update() on the next frame.
void Item::updateQuickslot() {
	scenes::GameScene::updateItemDisplays = true;
}

// ---------------------------------------------------------------------------
// Bundlable (:589-627).
// ---------------------------------------------------------------------------

// Java (:589-601). Key order and conditionals verbatim.
void Item::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(QUANTITY, quantity_);
	bundle.putInt(LEVEL, level_);
	bundle.putBool(LEVEL_KNOWN, levelKnown);
	bundle.putBool(CURSED, cursed);
	bundle.putBool(CURSED_KNOWN, cursedKnown);
	// Java (:596-598): if (Dungeon.quickslot.contains(this)) put the slot.
	// A stack-allocated item (tests, locals) has no shared owner and so can
	// never be in the quickslot; selfRef() would refuse, so it is skipped.
	if (!weak_from_this().expired()) {
		const spd::Ref<Item> self = const_cast<Item*>(this)->selfRef();
		if (Dungeon::quickslot.contains(self)) {
			bundle.putInt(QUICKSLOT, Dungeon::quickslot.getSlot(self));
		}
	}
	bundle.putBool(KEPT_LOST, keptThoughLostInvent);
	if (customNoteID != -1) bundle.putInt(CUSTOM_NOTE_ID, customNoteID);
}

// Java (:603-627). The level is applied through the virtual upgrade/degrade,
// exactly like Java (a Weapon's override runs during restore).
void Item::restoreFromBundle(spd::Bundle& bundle) {
	quantity_ = bundle.getInt(QUANTITY);
	levelKnown = bundle.getBoolean(LEVEL_KNOWN);
	cursedKnown = bundle.getBoolean(CURSED_KNOWN);

	// Java spells this local `level`, shadowing the method; renamed only.
	const int savedLevel = bundle.getInt(LEVEL);
	if (savedLevel > 0) {
		upgrade(savedLevel);
	} else if (savedLevel < 0) {
		degrade(-savedLevel);
	}

	cursed = bundle.getBoolean(CURSED);

	// Java (:618-623): only while Belongings is restoring. The port cannot hand
	// `this` to Dungeon::quickslot yet -- the registry owns a raw pointer until
	// the bag graph adopts the item -- so the saved slot is stashed and applied
	// by Belongings::restoreFromBundle after adoption (see Belongings.h).
	if (actors::hero::Belongings::bundleRestoring &&
	    bundle.contains(QUICKSLOT)) {
		quickslotHint = bundle.getInt(QUICKSLOT);
	}

	keptThoughLostInvent = bundle.getBoolean(KEPT_LOST);
	if (bundle.contains(CUSTOM_NOTE_ID)) customNoteID = bundle.getInt(CUSTOM_NOTE_ID);
}

// PORT ADDITION (Wave 49), see Item.h: the deferred half of Java's inline
// Dungeon.quickslot.setSlot at :621.
int32_t Item::takeQuickslotHint() {
	const int32_t slot = quickslotHint;
	quickslotHint = -1;
	return slot;
}

// ---------------------------------------------------------------------------
// Targeting/throwing (:629-706).
// ---------------------------------------------------------------------------

// Java (:629-631).
int32_t Item::targetingPos(actors::hero::Hero* user, int32_t dst) {
	return throwPos(user, dst);
}

// Java (:633-635): new Ballistica(user.pos, dst, PROJECTILE).collisionPos.
int32_t Item::throwPos(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Item::throwPos: user is null (Java NPE'd at user.pos, "
			"Item.java:634)");
	}
	const mechanics::Ballistica bolt(user->pos, dst,
	                                 mechanics::Ballistica::PROJECTILE);
	// The constructor always sets collisionPos (Java unboxes the Integer, so
	// a null would NPE there too).
	return *bolt.collisionPos;
}

// Java (:637-639): Sample.INSTANCE.play(Assets.Sounds.MISS, 0.6f, 0.6f, 1.5f).
// The 4-arg Java overload derives volume = max(left, right) = 0.6f and
// pan = right - left = 0; the port's Sample has no pan parameter, so the
// volume/pitch pair is exact.
void Item::throwSound() {
	watabou::noosa::Sample::instance().play(Assets::Sounds::MISS, 0.6f, 1.5f);
}

namespace {

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr), so
// refuse first -- the WandOfBlastWave/RockfallTrap convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:641-698). The missile flight, the zap animation and the hero sprite
// are the VFX layer; the callback body (detach, onThrow, the improvised
// projectile talent, turn spending) is game state and always runs -- inline
// when no sprite can animate it (the CursedWand::FX convention).
void Item::cast(actors::hero::Hero* user, int32_t dst) {
	const int32_t cell = throwPos(user, dst);

	// Java: user.sprite.zap( cell ); -- headless has no sprite.
	if (user->sprite != nullptr) {
		user->sprite->zap(cell);
	}

	user->busy();

	throwSound();

	actors::Char* const enemy = actors::Actor::findChar(cell);
	ui::QuickSlotButton::target(enemy);

	const float delay = castDelay(user, cell);

	// Java's anonymous Callback. It captures the same state the Java class
	// did; item_/user_/enemy_ are borrows (the bag, Dungeon and the Actor list
	// own them), exactly like CursedWand's ZapCallback.
	class CastCallback : public watabou::utils::Callback {
	public:
		CastCallback(Item* item, actors::hero::Hero* user,
		             actors::Char* enemy, int32_t cell, float delay)
		    : item_(item), user_(user), enemy_(enemy), cell_(cell),
		      delay_(delay) {}

		void call() override {
			curUser = user_;
			const spd::Ref<Item> i =
				item_->detach(&user_->belongings.backpack);

			if (enemy_ == nullptr) {
				user_->spend(delay_);
				if (i != nullptr) i->onThrow(cell_);
				user_->next();
				return;
			}

			if (i != nullptr) i->onThrow(cell_);

			if (curUser->hasTalent(
			        actors::hero::Talent::IMPROVISED_PROJECTILES) &&
			    !item_->isInstanceOf(kMissileWeaponName) &&
			    curUser->buff(kImprovisedProjectileCooldownName) ==
			        nullptr) {
				if (enemy_->alignment != curUser->alignment) {
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::HIT);
					actors::buffs::Buff::affect<actors::buffs::Blindness>(
						refOf(*enemy_,
						      "Item::cast(improvised projectiles)"),
						kBlindnessName,
						1.0f + static_cast<float>(
						           curUser->pointsInTalent(
						               actors::hero::Talent::
						                   IMPROVISED_PROJECTILES)));
					actors::buffs::Buff::affect<
						actors::hero::talent::
							ImprovisedProjectileCooldown>(
						refOf(*curUser,
						      "Item::cast(improvised projectiles)"),
						kImprovisedProjectileCooldownName, 50.0f);
				}
			}

			if (const spd::Ref<actors::buffs::Buff> lethalMomentum =
			        user_->buff(kLethalMomentumTrackerName);
			    lethalMomentum != nullptr) {
				lethalMomentum->detach();
				user_->next();
			} else {
				user_->spendAndNext(delay_);
			}
		}

	private:
		Item* item_;
		actors::hero::Hero* user_;
		actors::Char* enemy_;
		int32_t cell_;
		float delay_;
	};

	const spd::Ref<watabou::utils::Callback> callback =
		spd::makeRef<CastCallback>(this, user, enemy, cell, delay);

	// Java's `user.sprite.parent.recycle(MissileSprite.class)` needs both the
	// hero sprite's group and (for the enemy overload) the enemy sprite.
	watabou::noosa::Group* const group =
		user->sprite != nullptr ? user->sprite->parent : nullptr;
	if (group != nullptr && (enemy == nullptr || enemy->sprite != nullptr)) {
		actors::sprites::MissileSprite& missile =
			actors::sprites::MissileSprite::obtain(*group);
		if (enemy != nullptr) {
			missile.reset(user->sprite, enemy->sprite, this, callback);
		} else {
			missile.reset(user->sprite, cell, this, callback);
		}
	} else {
		// No missile animation can run: run the callback body now, like
		// CursedWand::FX does for its MagicMissile bolt.
		callback->call();
	}
}

float Item::castDelay(actors::Char* user, int32_t cell) {
	(void)user;
	(void)cell;
	return TIME_TO_THROW;
}

float Item::pickupDelay() {
	return TIME_TO_PICK_UP;
}

// Java (:710-713).
void Item::setCurrent(actors::hero::Hero* hero) {
	curUser = hero;
	curItem = selfRef();
}

// ---------------------------------------------------------------------------
// -fno-rtti seams.
// ---------------------------------------------------------------------------

const char* Item::javaClassName() const {
	return kName;
}

// Java chain: Item -> java.lang.Object.
const messages::MessageClass* Item::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{kName, &kObjectClass};
	return &kItemClass;
}

const messages::MessageClass* Item::messageClass() const {
	return staticMessageClass();
}

// Base body answers for Item itself only; subclasses link their own name.
bool Item::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

// The Ref Java's `this` always is.
spd::Ref<Item> Item::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Item::selfRef() on an unmanaged Item (%s): construct it with "
			"spd::makeRef or the class registry. Java's GC could always "
			"produce this reference; the port's shared ownership must be "
			"able to.", javaClassName());
	}
	return shared_from_this();
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Item", Item);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
