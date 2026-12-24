// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfUpgrade (SPN v4.0.3), implementation. ScrollOfUpgrade.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"

#include <cstring>
#include <utility>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUpgrade.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using armor::Armor;
using weapon::Weapon;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";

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
const char* const kDegradeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";

// Buff statics take a Ref<Char> because Char is Ref-owned (Potion.cpp).
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::detach cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:47-54).
ScrollOfUpgrade::ScrollOfUpgrade() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_UPGRADE;
	// icon = ItemSpriteSheet.Icons.SCROLL_UPGRADE -- unported asset id.
	// preferredBag = Belongings.Backpack.class -- the registry entry.
	preferredBag = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$"
		"Backpack");
	unique = true;
	talentFactor = 2.0f;
}

// Java (:56-59).
bool ScrollOfUpgrade::usableOnItem(Item& item) {
	return item.isUpgradable();
}

// Java (:61-66): GameScene.show(new WndUpgrade(this, item, identifiedByUse)).
void ScrollOfUpgrade::onItemSelected(Item& item) {
	// WndUpgrade holds Refs (Java's window pins the objects); an unmanaged
	// item cannot supply one.
	const spd::Ref<Item> toUpgrade = item.weak_from_this().lock();
	if (toUpgrade == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"ScrollOfUpgrade::onItemSelected: unmanaged Item (%s); WndUpgrade "
			"holds spd::Refs, the ownership Java's GC always had",
			item.javaClassName());
	}
	scenes::GameScene::show(
		spd::makeRef<windows::WndUpgrade>(selfRef(), toUpgrade, identifiedByUse));
}

// Java (:68-72).
void ScrollOfUpgrade::reShowSelector(bool force) {
	identifiedByUse = force;
	curItem = selfRef();
	selectItem();
}

// Java (:74-78). The anonymous WndBag.ItemSelector is rebuilt from this
// class's selector methods (InventoryScroll::selectItem builds the same
// adapter for the open flow).
spd::Ref<windows::WndBag::ItemSelector> ScrollOfUpgrade::getSelector(
	bool force) {
	identifiedByUse = force;
	curItem = selfRef();

	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(ScrollOfUpgrade& scroll) : scroll_(scroll) {}

		std::string textPrompt() override {
			return scroll_.textPrompt().str();
		}

		const spd::Class* preferredBag() override {
			return scroll_.preferredBag;
		}

		bool itemSelectable(spd::Ref<items::Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfUpgrade::Selector::itemSelectable: item is null "
					"(Java NPE'd in usableOnItem)");
			}
			return scroll_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<items::Item> item) override {
			scroll_.onSelect(item.get());
		}

	private:
		ScrollOfUpgrade& scroll_;
	};

	return spd::makeRef<Selector>(*this);
}

// Java (:80-147).
Item& ScrollOfUpgrade::upgradeItem(Item& item) {
	ScrollOfUpgrade::upgrade(curUser);

	// Java: Degrade.detach( curUser, Degrade.class );
	if (curUser != nullptr && curUser->buff(kDegradeName) != nullptr) {
		actors::buffs::Buff::detach(
			refOf(*curUser, "ScrollOfUpgrade::upgradeItem"), kDegradeName);
	}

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
			utils::GLog::w(messages::Messages::get(
				weapon::Weapon::staticMessageClass(), "hardening_gone"));
		} else if (hadGoodEnchant && !w.hasGoodEnchant()) {
			utils::GLog::w(messages::Messages::get(
				weapon::Weapon::staticMessageClass(), "incompatible"));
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
			utils::GLog::w(messages::Messages::get(
				armor::Armor::staticMessageClass(), "hardening_gone"));
		} else if (hadGoodGlyph && !a.hasGoodGlyph()) {
			utils::GLog::w(messages::Messages::get(
				armor::Armor::staticMessageClass(), "incompatible"));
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

	Badges::validateItemLevelAquired(item);
	Statistics::upgradesUsed++;
	Badges::validateMageUnlock();
	journal::Catalog::countUse(spd::findClass(item.javaClassName()));

	return item;
}

// Java (:149-151).
void ScrollOfUpgrade::upgrade(actors::hero::Hero* hero) {
	if (hero != nullptr && hero->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			hero->sprite->emitter();
		if (emitter != nullptr) {
			emitter->start(effects::Speck::factory(effects::Speck::UP), 0.2f,
			               3);
		}
	}
}

// Java (:153-156).
void ScrollOfUpgrade::weakenCurse(actors::hero::Hero* hero) {
	utils::GLog::p(messages::Messages::get(
		ScrollOfUpgrade::staticMessageClass(), "weaken_curse"));
	if (hero != nullptr && hero->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			hero->sprite->emitter();
		if (emitter != nullptr) {
			emitter->start(effects::particles::ShadowParticle::UP, 0.05f, 5);
		}
	}
}

// Java (:158-162).
void ScrollOfUpgrade::removeCurse(actors::hero::Hero* hero) {
	utils::GLog::p(messages::Messages::get(
		ScrollOfUpgrade::staticMessageClass(), "remove_curse"));
	if (hero != nullptr && hero->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			hero->sprite->emitter();
		if (emitter != nullptr) {
			emitter->start(effects::particles::ShadowParticle::UP, 0.05f,
			               10);
		}
	}
	Badges::validateClericUnlock();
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
	static const messages::MessageClass kScrollOfUpgradeClass{
		kName, InventoryScroll::staticMessageClass()};
	return &kScrollOfUpgradeClass;
}

const messages::MessageClass* ScrollOfUpgrade::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfUpgrade::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryScroll::isInstanceOf(javaClassName);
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
