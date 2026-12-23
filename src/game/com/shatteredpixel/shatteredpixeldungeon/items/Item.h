// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Item
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/Item.java
//   (727 lines)
// for everything that does not need the Hero, the UI or the sprite layer --
// the exceptions are glowing() (:511-513), whose Java return type is the
// nested ItemSprite.Glowing, and emitter() (:515), which returns the noosa
// particle Emitter the ItemSprite attaches (see the declarations below):
//
//   * the complete field set (:73-101) -- see the FIELD NAME MAP below for the
//     four renames C++ forces;
//   * the stackable/unique/upgradable predicates, name/desc/title/status via
//     the real Messages text layer (:485-574), price/value helpers;
//   * Bundlable (:580-627) with Java's exact keys, including the quickslotpos
//     hint (deferred on restore -- see below);
//   - split()/duplicate() (:287-317) and the level/upgrade/degrade family
//     (:373-441), which only need the class registry;
//   * merge() and isSimilar() (:197-204, :367-369), the two methods Heap's
//     stacking logic is built on.
//
// FIELD NAME MAP (Java fields whose names collide with a C++ method of the
// same class -- C++ cannot have both spellings, so the FIELD gets the
// underscore and the method keeps the Java name, the same rule Buff follows):
//
//   Java field            C++ field          Java method that forced it
//   int level             level_             int level()
//   int quantity          quantity_          int quantity()
//   String defaultAction  defaultAction_     String defaultAction()
//   int image             image_             int image()
//
// The brief mentions Java fields `stack` and `identified`; this Java version
// has neither. `stack` is `stackable` (:80) and "identified" is the derived
// `isIdentified()` (:451-453) = levelKnown && cursedKnown. No extra field is
// invented for them.
//
// METHODS THAT KEEP THEIR JAVA NAME BUT NOT THEIR JAVA TYPE:
//   * virtual() (:559-566) -- `virtual` is a C++ keyword, so the method is
//     virtualItem(). QuickSlot::convertToPlaceholder() calls it to turn an
//     item into its zero-quantity placeholder.
//   * every method returning `this` returns Item& here (level, upgrade,
//     degrade, identify, merge). Java's reference return and C++'s reference
//     return mean the same thing; callers that need a Ref use the one they
//     already hold.
//
// PICKUP / THROW / DROP (Wave 54 lane A): doPickUp (both overloads), doThrow,
// doDrop and execute's DROP/THROW gates are Java's bodies over the ported
// Hero/Belongings/Bag/QuickSlot/Level::drop. The only reductions are the
// rendering-only calls: GameScene.pickUp is wired to the toolbar's flying-item
// animation (a no-op without a live scene, exactly like Java's scene == null
// check), and the heap sprite's drop is guarded like every other sprite call
// (Char::sprite policy).
// identify() is fully ported, including Java's live-Hero Catalog/Statistics
// bookkeeping (buffedLvl() is fully ported against Hero/Belongings/Degrade).
// The exact list is on each declaration. With Dungeon.hero unset (headless
// tests) those branches are exactly Java's own null-hero branches.
//
// QUICKSLOT SAVE KEY: Java writes "quickslotpos" when Dungeon.quickslot holds
// the item, and reads it back only while Belongings.bundleRestoring. Both sides
// are ported, but the restore cannot run inline like Java's
// Dungeon.quickslot.setSlot(slot, this): the class registry restores an item
// (Bundle::get -> factory -> restoreFromBundle) before any spd::Ref owns it,
// so `this` is not yet a shared item and QuickSlot cannot hold it. Instead
// restoreFromBundle stashes the saved slot on the item (takeQuickslotHint())
// and Belongings::restoreFromBundle applies it once the bag graph has adopted
// every item (see Belongings.h for the mechanism).
//
// THROWER: the static CellSelector.Listener `thrower` (:715-726) is ported as
// the nested Thrower, defined in Item.cpp so this header keeps only its name
// (the ArmorAbility::UseListener pattern). doThrow() installs it through the
// ported GameScene::selectCell. Item.h includes scenes/CellSelector.h for the
// field's Java type, the same way it includes ItemSprite.h for Glowing.
//
// OWNERSHIP: items have identity and are shared between heaps and bags, so a
// Ref<Item> is the port's item reference (compat.h). Item derives
// enable_shared_from_this; construct with spd::makeRef or the class registry.
#pragma once

#include <cstdint>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Unported dependencies, forward-declared in their Java packages.
namespace actors {
class Char;
namespace hero {
class Hero;
}
}  // namespace actors
namespace messages {
struct MessageClass;
}
namespace items {

// Bag lives in items::bags (its Java package is
// com.shatteredpixel.shatteredpixeldungeon.items.bags), so the forward
// declaration must be inside items for `bags::Bag` to name the real class.
namespace bags {
class Bag;
}

// Loud refusal for a dependency that has no port yet. Same policy as
// Level.cpp's file-local unportedMethod() and the registry's
// unportedClass(): a silent skip would act on missing objects, which is the
// undiagnosable failure mode. Defined once in Item.cpp so every class of the
// item foundation shares it.
[[noreturn]] void unportedMethod(const char* method, const char* dependency);

// Java: public class Item implements Bundlable (Item.java:61). Concrete in
// Java (it has a public no-arg constructor) and concrete here; registered in
// the class registry by Item.cpp.
class Item : public spd::Bundlable,
             public std::enable_shared_from_this<Item> {
public:
	// Java (:63-64): protected static final String TXT_TO_STRING_LVL = "%s %+d";
	// and TXT_TO_STRING_X = "%s x%d". Protected in Java; kept protected.
	// Java (:66-68): the action time costs.
	static constexpr float TIME_TO_THROW = 1.0f;
	static constexpr float TIME_TO_PICK_UP = 1.0f;
	static constexpr float TIME_TO_DROP = 1.0f;

	// Java (:70-71).
	static constexpr const char* AC_DROP = "DROP";
	static constexpr const char* AC_THROW = "THROW";

	// Java's declaration order and access modifiers are kept (:73-101).
	// Java (:73): protected String defaultAction; -- Java's default is null,
	// which spd::String cannot express; the EMPTY string is the port's null
	// (same convention as Buff::heroMessage). No Java code assigns "".
protected:
	spd::String defaultAction_;

public:
	// Java (:74): public boolean usesTargeting;
	bool usesTargeting = false;

	// Java (:77): public int image = 0; -- renamed image_, see FIELD NAME MAP.
	int32_t image_ = 0;
	// Java (:78): public int icon = -1; -- identifier for randomized images.
	int32_t icon = -1;

	// Java (:80): public boolean stackable = false;
	bool stackable = false;
	// Java (:81): protected int quantity = 1;
protected:
	int32_t quantity_ = 1;

public:
	// Java (:82): public boolean dropsDownHeap = false;
	bool dropsDownHeap = false;

	// Java (:86): public boolean levelKnown = false;
	bool levelKnown = false;

	// Java (:88-89): public boolean cursed; public boolean cursedKnown;
	bool cursed = false;
	bool cursedKnown = false;

	// Java (:92): unique items persist through revival.
	bool unique = false;
	// Java (:96): preserved even if the hero's inventory is lost.
	bool keptThoughLostInvent = false;
	// Java (:99): whether an item can be included in heroes remains.
	bool bones = false;
	// Java (:101): public int customNoteID = -1;
	int32_t customNoteID = -1;

private:
	// Java (:84): private int level = 0; -- renamed level_, see FIELD NAME MAP.
	int32_t level_ = 0;

	// PORT ADDITION (Wave 49): the saved "quickslotpos" of this item, stashed
	// by restoreFromBundle while Belongings::bundleRestoring and consumed by
	// Belongings::restoreFromBundle after adoption (takeQuickslotHint()).
	// -1 = no saved slot. Java has no such field: it calls
	// Dungeon.quickslot.setSlot(slot, this) inline, which needs `this` to
	// already be a reference object.
	int32_t quickslotHint = -1;

public:

	~Item() override = default;

	// -----------------------------------------------------------------
	// Actions (:110-188).
	// -----------------------------------------------------------------
	// Java's Hero parameter is kept (a raw borrow: the caller owns it); the
	// base body never dereferences it.
	virtual spd::ArrayList<spd::String> actions(actors::hero::Hero* hero);

	// Java (:117-119): Messages.get(this, "ac_" + action). Fully ported.
	virtual spd::String actionName(const spd::String& action,
	                               actors::hero::Hero* hero);

	// Java (:121-123): final boolean doPickUp(Hero) -> doPickUp(hero, hero.pos).
	// A null hero is Java's NPE at hero.pos.
	bool doPickUp(actors::hero::Hero* hero);

	// Java (:125-136): collect into the backpack; on success the toolbar
	// pickup animation (UI seam, see the .cpp), the ITEM sample and
	// hero.spendAndNext(pickupDelay()); otherwise false. A null hero is
	// Java's NPE at hero.belongings.
	virtual bool doPickUp(actors::hero::Hero* hero, int32_t pos);

	// Java (:138-142): spend a turn, then Level::drop(detachAll(backpack),
	// hero.pos); the heap sprite's drop runs only when a sprite exists.
	virtual void doDrop(actors::hero::Hero* hero);

	// Java (:145-147). Fully ported.
	virtual void reset();

	// Java (:149-151). Fully ported.
	bool keptThroughLostInventory() const;

	// Java (:153-155). Fully ported: GameScene.selectCell(thrower).
	virtual void doThrow(actors::hero::Hero* hero);

	// Java (:157-176): GameScene.cancel(), then the DROP/THROW gate
	// (backpack.contains(this) || isEquipped(hero)) dispatches doDrop()/
	// doThrow(). An action that is neither DROP nor THROW returns, exactly
	// like Java's fall-through.
	virtual void execute(actors::hero::Hero* hero, const spd::String& action);

	// Java (:179-181). Fully ported.
	virtual spd::String defaultAction();

	// Java (:183-188): run the default action when there is one. No-op when
	// defaultAction() is empty (= Java null).
	virtual void execute(actors::hero::Hero* hero);

	// Java (:190-195). PARTIAL: Dungeon.level.drop() is real (Level::drop is
	// ported); the sprite drop is skipped when sprite is null (headless),
	// exactly like Char's sprite handling.
	virtual void onThrow(int32_t cell);

	// Java (:197-204). Fully ported; returns the merged item by reference
	// (Java returns `this`).
	virtual Item& merge(Item& other);

	// Java (:206-280). Fully ported: the container walk, the stacking merge,
	// the sorted insertion, and the Badges/Catalog/Statistics/TippedDart
	// hooks at their Java call sites.
	virtual bool collect(bags::Bag* container);

	// Java (:282-284): final boolean collect() -> Dungeon.hero.belongings.
	// Real; it throws Java's NPE when Dungeon.hero is null.
	bool collect();

	// Java (:286-306). Fully ported through the class registry: Java's
	// Reflection.newInstance(getClass()) is spd::newInstance(javaClassName()).
	// Returns null when the registry cannot build the class, exactly like
	// Java's `if (split == null) return null`.
	virtual spd::Ref<Item> split(int32_t amount);

	// Java (:308-317). Same mechanism as split().
	spd::Ref<Item> duplicate();

	// Java (:319-343): final Item detach(Bag). Fully ported: the quantity
	// logic is Java's, and a stackable item at quantity 1 is first converted to
	// its zero-quantity quickslot placeholder (Dungeon.quickslot), then
	// detached through detachAll().
	spd::Ref<Item> detach(bags::Bag* container);

	// Java (:345-365): final Item detachAll(Bag). Ported: the quickslot clear,
	// the bag walk (nested bags included), onDetach, grabItems and the update.
	spd::Ref<Item> detachAll(bags::Bag* container);

	// Java (:367-369): getClass() == item.getClass(). With no RTTI the class
	// IS the JVM binary name (nested classes use '$'), so this compares
// javaClassName() strings.
	virtual bool isSimilar(const Item& item) const;

	// Java (:371). Empty by default; fully ported.
	virtual void onDetach();

	// Java (:373-376): final trueLevel() -- ignores all modifiers.
	int trueLevel() const;

	// Java (:378-381). Fully ported.
	virtual int level() const;

	// Java (:383-393). Fully ported: with no hero (or no Degrade buff) it is
	// level(); with both it is Degrade::reduceLevel(level()) when the item is
	// equipped or belongs to the hero's belongings.
	virtual int buffedLvl();

	// Java (:395-401). Fully ported.
	virtual Item& level(int32_t value);

	// Java (:403-410). Fully ported.
	virtual Item& upgrade();

	// Java (:412-418): final upgrade(int) -- calls the virtual upgrade() n
	// times, exactly like Java.
	Item& upgrade(int32_t n);

	// Java (:420-432).
	virtual Item& degrade();
	Item& degrade(int32_t n);

	// Java (:435-445).
	int visiblyUpgraded();
	int buffedVisiblyUpgraded();
	bool visiblyCursed();

	// Java (:447-457). isEquipped's base body ignores the hero and returns
	// false; subclasses compare against Belongings (KindofMisc's artifact
	// branch still refuses).
	virtual bool isUpgradable();
	virtual bool isIdentified();
	virtual bool isEquipped(actors::hero::Hero* hero);

	// Java (:459-475). identify() is final; identify(boolean) is virtual.
	Item& identify();
	virtual Item& identify(bool byHero);

	// Java (:477-479). No-op by default; fully ported.
	virtual void onHeroGainExp(float levelPercent, actors::hero::Hero* hero);

	// Java (:481-483). Ported: the hero emitter's EVOKE burst (a headless hero
	// has no sprite/emitter and is a no-op, like other sprite-only effects).
	static void evoke(actors::hero::Hero* hero);

	// Java (:103-108): public static final Comparator<Item> itemComparator,
	// ordering by Generator.Category.order(). Ported over Generator::order().
	static int itemComparator(const Item& lhs, const Item& rhs);

	// Java (:485-497). Fully ported.
	virtual spd::String title();

	// Java (:499-505).
	virtual spd::String name();
	spd::String trueName() const;

	// Java (:507-509): public int image() -- the field is image_. The
	// accessor is const (read-only): a const Item& -- ItemSprite's view, the
	// window code and tests -- can read the sprite id without touching the
	// field. No subclass overrides it, so the const signature is safe.
	virtual int32_t image() const;
	// PORT ADDITION: the write half of Java's public `image` field, which Java
	// code assigns directly (e.g. Trinity.java:143 copies the equipped
	// weapon's image onto a temporary item, Blandfruit.java:171 re-images a
	// potion). C++ callers get a named setter instead of poking image_.
	void setImage(int32_t image);

	// Java (:511-513): public ItemSprite.Glowing glowing() { return null; }
	// The base item does not glow; subclasses override. Java's return type is
	// the nested ItemSprite.Glowing, so Item.h includes the sprite header --
	// the one deliberate item-model -> sprite-layer dependency, because C++
	// cannot name a nested type of a forward-declared class and forking the
	// type would break Java parity. The returned object is borrowed: Java's
	// overrides keep static Glowing fields, and the port's registry does the
	// same (see Item.cpp).
	virtual const sprites::ItemSprite::Glowing* glowing() const;

	// Java (:515): public Emitter emitter() { return null; } -- the per-item
	// particle hook. ItemSprite.view(Item) attaches a non-null emitter to the
	// heap sprite's parent group and erases the old one on a re-view (Wave 48
	// lane A); the base item has none, subclasses override (Java: SpiritBow,
	// Tengu's bomb/fire items, HolyLance).
	virtual watabou::noosa::particles::Emitter* emitter();

	// Java (:517-538). Complete: with a hero, the journal's custom note for
	// this item (or its type) prefixes desc(); otherwise this is desc().
	virtual spd::String info();
	virtual spd::String desc();

	// Java (:540-547).
	int quantity() const;
	Item& quantity(int32_t value);

	// Java (:549-557). Base value is 0; subclasses price themselves.
	virtual int value();
	virtual int energyVal();

	// Java (:559-570). virtual() is renamed virtualItem() (`virtual` is a C++
	// keyword); its ported caller is QuickSlot::convertToPlaceholder().
	// random() is fully ported (returns *this).
	virtual spd::Ref<Item> virtualItem();
	virtual Item& random();

	// Java (:572-574): returns null when quantity == 1. C++ has no null
	// String, so the port returns the EMPTY string (Buff::heroMessage rule).
	virtual spd::String status();

	// Java (:576-578): GameScene.updateItemDisplays = true. The flag is real
	// scene state: GameScene::update() consumes it at the top of the frame and
	// refreshes the quickslot/inventory displays (see GameScene.h).
	static void updateQuickslot();

	// Java (:589-627). Keys verbatim; see the header note for quickslotpos.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// PORT ADDITION (Wave 49): returns the "quickslotpos" restoreFromBundle
	// stashed while Belongings.bundleRestoring, and clears it (-1 = none).
	// Belongings::restoreFromBundle calls this after adopting the item, when a
	// spd::Ref exists, and hands the slot to Dungeon::quickslot.setSlot() --
	// Java does that inline at Item.java:619-623, which the port cannot
	// because the registry restores an item before any Ref owns it.
	int32_t takeQuickslotHint();

	// Java (:629-706). targetingPos/throwPos are fully ported over
	// Ballistica; throwSound plays Assets.Sounds.MISS through Sample; cast
	// runs the callback body inline when no missile sprite can animate it
	// (headless) and hands the callback to MissileSprite otherwise;
	// castDelay/pickupDelay are fully ported.
	virtual int32_t targetingPos(actors::hero::Hero* user, int32_t dst);
	virtual int32_t throwPos(actors::hero::Hero* user, int32_t dst);
	virtual void throwSound();
	virtual void cast(actors::hero::Hero* user, int32_t dst);
	virtual float castDelay(actors::Char* user, int32_t cell);
	virtual float pickupDelay();

	// Java (:710-713). Fully ported (curItem is a Ref, see below).
	void setCurrent(actors::hero::Hero* hero);

	// Bundlable. Item is concrete in Java (and here), so it spells its own
	// save name; subclasses override.
	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// -fno-rtti seams (same shape as Buff's).
	// -----------------------------------------------------------------
	// Java messages lookups key off getClass(); the port keys off the binary
	// Java name plus the superclass chain.
	virtual const messages::MessageClass* messageClass() const;
	// This class's own chain, usable without an instance: Java elsewhere
	// calls Messages.get(Item.class, key) (e.g. Weapon.Enchantment.name()),
	// which needs the Class object rather than an object. The convention is
	// uniform across the port: messageClass() returns staticMessageClass().
	static const messages::MessageClass* staticMessageClass();
	// Models Class.forName(name).isInstance(this): true iff this object's
	// class is `javaClassName` or a subclass. Base body answers for Item
	// itself; subclasses link their own name onto it.
	virtual bool isInstanceOf(const char* javaClassName) const;

	// The Ref Java's `this` always is (any Java object reference). Public
	// because Java code hands items across classes freely (a window
	// constructor, a selector callback); an unmanaged instance refuses
	// loudly, the rule Buff::selfRef()/Char::selfRefAsActor() apply.
	spd::Ref<Item> selfRef();

protected:
	// Java (:580-587) keys, private in Java -- file-local in Item.cpp, like
	// Buff's MNEMONIC_EXTENDED.

	// Java (:708-709): protected static Hero curUser = null;
	// protected static Item curItem = null;
	// curUser is a borrow (Dungeon owns the hero); curItem is a Ref because
	// Java's static field keeps the item alive.
	static actors::hero::Hero* curUser;
	static spd::Ref<Item> curItem;

	// Java (:715-726): protected static CellSelector.Listener thrower = new
	// CellSelector.Listener() { ... }. The anonymous class becomes the nested
	// Thrower (defined in Item.cpp) so it can read curUser/curItem exactly
	// like Java's anonymous inner class; the field keeps Java's interface
	// type and is a Ref because Java's static field keeps it alive.
	class Thrower;
	static spd::Ref<scenes::CellSelector::Listener> thrower;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
