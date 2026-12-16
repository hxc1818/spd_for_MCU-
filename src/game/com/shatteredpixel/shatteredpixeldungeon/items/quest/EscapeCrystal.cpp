// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// EscapeCrystal (SPN v4.0.3). See EscapeCrystal.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java (:60-67). image is an unported asset id.
EscapeCrystal::EscapeCrystal() {
	unique = true;
	defaultAction_ = AC_USE;
}

// Java (:69-74): a fresh list, no drop or throw.
spd::ArrayList<spd::String> EscapeCrystal::actions(
	actors::hero::Hero* hero) {
	(void)hero;
	spd::ArrayList<spd::String> actions;
	actions.add(spd::String(AC_USE));
	return actions;
}

// Java (:76-257). LOUD STUB: the vault branch is the scoring windows plus the
// WndBag item selector, the non-vault branch is WndError.
void EscapeCrystal::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_USE)) {
		unportedMethod("EscapeCrystal::execute",
		               "the vault scoring windows, WndBag item selector, "
		               "WndError and InterlevelScene");
	}
}

// Java (:259-311). LOUD STUB: Hero::live and Item::detachAll are themselves
// loud stubs, and the InterlevelScene transition is unported.
void EscapeCrystal::leaveVault(spd::Ref<Item> preserve, int score) {
	(void)preserve;
	(void)score;
	unportedMethod("EscapeCrystal::leaveVault",
	               "Hero::live, Item::detachAll and InterlevelScene");
}

// Java (:264-286).
void EscapeCrystal::storeHeroBelongings(actors::hero::Hero& hero) {
	storedItems = spd::Bundle();

	spd::Bundle belongings;
	hero.belongings.storeInBundle(belongings);
	storedItems->putBundle(BELONGINGS, belongings);

	spd::Bundle quickslots;
	Dungeon::quickslot.storePlaceholders(quickslots);
	storedItems->putBundle(QUICKSLOTS, quickslots);

	storedItems->putInt(GOLD, Dungeon::gold);
	storedItems->putInt(ENERGY, Dungeon::energy);

	Dungeon::quickslot.reset();
	// Java: updateQuickslot(); -- a UI refresh of the quickslot button, with no
	// game-state effect. The quickslot UI is not ported.
	Dungeon::gold = 0;
	Dungeon::energy = 0;
	hero.belongings.clear();
}

// Java (:288-337).
void EscapeCrystal::restoreHeroBelongings(actors::hero::Hero& hero,
                                          spd::Ref<Item> preserve) {
	if (!storedItems.has_value()) {
		// Java dereferences storedItems here; a null is an NPE.
		spd::throwJavaException(
			"NullPointerException",
			"EscapeCrystal::restoreHeroBelongings: no stored_items");
	}

	// We detach the item being preserved first, to cancel any equip-based
	// buffs (e.g. wand charging). detachAll is a loud stub, so a non-null
	// preserve refuses exactly where Java would start doing real work.
	if (preserve != nullptr) {
		preserve->detachAll(&hero.belongings.backpack);
	}

	hero.belongings.clear();

	Dungeon::quickslot.reset();
	// C++ cannot bind the temporary Bundle to the non-const reference Java's
	// object handle makes unnecessary; the local copies are semantically
	// identical (Bundle copies deep-copy).
	spd::Bundle quickslots = storedItems->getBundle(QUICKSLOTS);
	Dungeon::quickslot.restorePlaceholders(quickslots);
	// Java: updateQuickslot(); -- UI refresh, see storeHeroBelongings().

	spd::Bundle belongings = storedItems->getBundle(BELONGINGS);
	Dungeon::hero->belongings.restoreFromBundle(belongings);

	Dungeon::gold = storedItems->getInt(GOLD);
	Dungeon::energy = storedItems->getInt(ENERGY);

	if (preserve != nullptr) {
		if (!preserve->collect()) {
			// If the hero's inventory is full, the Imp drops the reward.
			actors::mobs::npcs::Imp::Quest::reward = preserve;
		}
	}

	storedItems.reset();
}

// Java (:339-342).
bool EscapeCrystal::isUpgradable() {
	return false;
}

// Java (:344-347).
bool EscapeCrystal::isIdentified() {
	return true;
}

// Java (:349-355).
void EscapeCrystal::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	if (storedItems.has_value()) {
		bundle.putBundle(STORED_ITEMS, *storedItems);
	}
}

// Java (:357-362).
void EscapeCrystal::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	if (bundle.contains(STORED_ITEMS)) {
		storedItems = bundle.getBundle(STORED_ITEMS);
	} else {
		storedItems.reset();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* EscapeCrystal::javaClassName() const {
	return kName;
}

const messages::MessageClass* EscapeCrystal::staticMessageClass() {
	static const messages::MessageClass kEscapeCrystalClass{
		kName, Item::staticMessageClass()};
	return &kEscapeCrystalClass;
}

const messages::MessageClass* EscapeCrystal::messageClass() const {
	return staticMessageClass();
}

bool EscapeCrystal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal",
	EscapeCrystal);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
