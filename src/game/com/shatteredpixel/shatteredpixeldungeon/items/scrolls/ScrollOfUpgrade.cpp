// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfUpgrade (SPN v4.0.3), implementation. ScrollOfUpgrade.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;
using armor::Armor;
using weapon::Weapon;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";
// The Java-only abstract base (see the header): kept for the Messages chain
// and for isInstanceOf, exactly as Java's Class object would be.
const char* const kInventoryScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

// The four item families upgradeItem() dispatches on. -fno-rtti: Java's
// `instanceof` is isInstanceOf(JVM binary name).
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";

}  // namespace

// Java (:47-54).
ScrollOfUpgrade::ScrollOfUpgrade() {
	// icon = ItemSpriteSheet.Icons.SCROLL_UPGRADE -- unported asset id.
	// preferredBag = Belongings.Backpack.class -- Bag is unported; the
	// selector flow that reads it is unported too (see the header).
	unique = true;
	talentFactor = 2.0f;
}

// Java (:56-59).
bool ScrollOfUpgrade::usableOnItem(Item& item) const {
	return item.isUpgradable();
}

// Java (:61-66).
void ScrollOfUpgrade::onItemSelected(Item& item) {
	(void)item;
	// GameScene.show(new WndUpgrade(this, item, identifiedByUse)) -- the
	// upgrade window and its selector flow are unported.
	unportedMethod("ScrollOfUpgrade::onItemSelected", "WndUpgrade");
}

// Java (:80-147).
Item& ScrollOfUpgrade::upgradeItem(Item& item) {
	ScrollOfUpgrade::upgrade(curUser);

	// Degrade.detach(curUser, Degrade.class) -- Degrade is unported, so no
	// Degrade buff can be attached; there is nothing to detach.

	// Java reassigns `item = <upgrade>()`; every ported override returns
	// *this, so the parameter already names the same object.
	if (item.isInstanceOf(kWeaponName)) {
		Weapon& w = static_cast<Weapon&>(item);
		const bool wasCursed = w.cursed;
		const bool wasHardened = w.enchantHardened;
		const bool hadCursedEnchant = w.hasCurseEnchant();
		const bool hadGoodEnchant = w.hasGoodEnchant();

		w.upgrade();

		if (w.cursedKnown && hadCursedEnchant && !w.hasCurseEnchant()) {
			removeCurse(Dungeon::hero.get());
		} else if (w.cursedKnown && wasCursed && !w.cursed) {
			weakenCurse(Dungeon::hero.get());
		}
		if (wasHardened && !w.enchantHardened) {
			// GLog.w(Messages.get(Weapon.class, "hardening_gone")) -- the
			// message log is unported.
		} else if (hadGoodEnchant && !w.hasGoodEnchant()) {
			// GLog.w(Messages.get(Weapon.class, "incompatible")) -- unported.
		}
	} else if (item.isInstanceOf(kArmorName)) {
		Armor& a = static_cast<Armor&>(item);
		const bool wasCursed = a.cursed;
		const bool wasHardened = a.glyphHardened;
		const bool hadCursedGlyph = a.hasCurseGlyph();
		const bool hadGoodGlyph = a.hasGoodGlyph();

		a.upgrade();

		if (a.cursedKnown && hadCursedGlyph && !a.hasCurseGlyph()) {
			removeCurse(Dungeon::hero.get());
		} else if (a.cursedKnown && wasCursed && !a.cursed) {
			weakenCurse(Dungeon::hero.get());
		}
		if (wasHardened && !a.glyphHardened) {
			// GLog.w(Messages.get(Armor.class, "hardening_gone")) -- unported.
		} else if (hadGoodGlyph && !a.hasGoodGlyph()) {
			// GLog.w(Messages.get(Armor.class, "incompatible")) -- unported.
		}
	} else if (item.isInstanceOf(kWandName) || item.isInstanceOf(kRingName)) {
		const bool wasCursed = item.cursed;

		item.upgrade();

		if (item.cursedKnown && wasCursed && !item.cursed) {
			removeCurse(Dungeon::hero.get());
		}
	} else {
		item.upgrade();
	}

	// Badges.validateItemLevelAquired(item) -- Badges is unported; it only
	// records an achievement.
	Statistics::upgradesUsed++;
	// Badges.validateMageUnlock() -- unported.
	// Catalog.countUse(item.getClass()) -- Catalog is unported.

	return item;
}

// Java (:149-151).
void ScrollOfUpgrade::upgrade(actors::hero::Hero* hero) {
	if (hero != nullptr && hero->sprite != nullptr) {
		unportedMethod("ScrollOfUpgrade::upgrade",
		               "HeroSprite emitter and Speck");
	}
}

// Java (:153-156).
void ScrollOfUpgrade::weakenCurse(actors::hero::Hero* hero) {
	// GLog.p(Messages.get(ScrollOfUpgrade.class, "weaken_curse")) -- the
	// message log is unported.
	if (hero != nullptr && hero->sprite != nullptr) {
		unportedMethod("ScrollOfUpgrade::weakenCurse",
		               "HeroSprite emitter and ShadowParticle");
	}
}

// Java (:158-162).
void ScrollOfUpgrade::removeCurse(actors::hero::Hero* hero) {
	// GLog.p(Messages.get(ScrollOfUpgrade.class, "remove_curse")) -- unported.
	if (hero != nullptr && hero->sprite != nullptr) {
		unportedMethod("ScrollOfUpgrade::removeCurse",
		               "HeroSprite emitter, ShadowParticle and Badges");
	}
}

// Java InventoryScroll (:38-50).
void ScrollOfUpgrade::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfUpgrade::doRead: curUser is null (Java NPE'd at "
				"curUser.belongings, InventoryScroll.java:43)");
		}
		// curItem = detach(curUser.belongings.backpack) -- Bag is unported.
	}
	// The identifiedByUse bookkeeping and GameScene.selectItem(itemSelector)
	// belong to the unported WndBag flow.
	unportedMethod("ScrollOfUpgrade::doRead",
	               "Bag (backpack detach), GameScene.selectItem and WndBag");
}

// Java (:164-167).
int ScrollOfUpgrade::value() {
	return isKnown() ? 50 * quantity() : Scroll::value();
}

// Java (:169-172).
int ScrollOfUpgrade::energyVal() {
	return isKnown() ? 10 * quantity() : Scroll::energyVal();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfUpgrade::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfUpgrade::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kInventoryScrollClass{
		kInventoryScrollName, &kScrollClass};
	static const messages::MessageClass kScrollOfUpgradeClass{
		kName, &kInventoryScrollClass};
	return &kScrollOfUpgradeClass;
}

const messages::MessageClass* ScrollOfUpgrade::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfUpgrade::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       std::strcmp(javaClassName, kInventoryScrollName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfUpgrade = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade",
	ScrollOfUpgrade);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
