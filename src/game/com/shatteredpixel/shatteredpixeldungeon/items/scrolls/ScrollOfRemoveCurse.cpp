// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRemoveCurse (SPN v4.0.3), implementation. ScrollOfRemoveCurse.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/TormentedSpirit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse";
const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kTormentedSpiritName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";
// The buff's dotted name for Char::buff()/Buff::detach().
const char* const kDegradeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";

// Buff::detach takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the Potion.cpp convention.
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

// Java InventoryScroll.itemSelector.onSelect() -> ScrollOfRemoveCurse.
// onItemSelected()'s item half: the uncurse effect, then the Degrade detach.
// Returns Java's `procced` for the caller's cleansed/not_cleansed message.
bool applyToItem(actors::hero::Hero* hero, Item& item) {
	bool procced = ScrollOfRemoveCurse::uncurse(hero, item);

	if (hero == nullptr) {
		// Java NPEs on curUser.buff right after uncurse(curUser, item).
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRemoveCurse::onItemSelected: curUser is null (Java "
			"NPE'd at curUser.buff, ScrollOfRemoveCurse.java:105)");
	}
	if (hero->buff(kDegradeName) != nullptr) {
		// Java: Degrade.detach(curUser, Degrade.class); procced = true;
		actors::buffs::Buff::detach(
			refOf(*hero, "ScrollOfRemoveCurse::onItemSelected"),
			kDegradeName);
		procced = true;
	}
	return procced;
}

}  // namespace

// Java (:47-50).
ScrollOfRemoveCurse::ScrollOfRemoveCurse() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_REMCURSE;
	// icon = ItemSpriteSheet.Icons.SCROLL_REMCURSE -- unported asset id.
	// preferredBag = Belongings.Backpack.class -- the registry entry.
	preferredBag = spd::findClass(kBackpackName);
}

// Java (:80-83).
bool ScrollOfRemoveCurse::usableOnItem(Item& item) {
	return uncursable(item);
}

// Java (:85-97).
bool ScrollOfRemoveCurse::uncursable(Item& item) {
	// Java: item.isEquipped(Dungeon.hero) && Dungeon.hero.buff(Degrade.class)
	// != null. The operands are swapped on purpose: isEquipped() is a loud stub
	// for a non-null hero on Weapon/Armor in this port, while the Degrade check
	// is null in every representable world (see the header).
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kDegradeName) != nullptr &&
	    item.isEquipped(Dungeon::hero.get())) {
		return true;
	}
	if ((item.isInstanceOf(kEquipableItemName) ||
	     item.isInstanceOf(kWandName)) &&
	    ((!item.isIdentified() && !item.cursedKnown) || item.cursed)) {
		return true;
	} else if (item.isInstanceOf(kWeaponName)) {
		return static_cast<weapon::Weapon&>(item).hasCurseEnchant();
	} else if (item.isInstanceOf(kArmorName)) {
		return static_cast<armor::Armor&>(item).hasCurseGlyph();
	} else {
		return false;
	}
}

// Java (:99-115).
void ScrollOfRemoveCurse::onItemSelected(Item& item) {
	// Java: new Flare( 6, 32 ).show( curUser.sprite, 2f ); -- needs the hero
	// sprite (null headless) and is rendering-only VFX.
	const bool procced = applyToItem(curUser, item);

	if (procced) {
		// Java: GLog.p( Messages.get(this, "cleansed") );
		utils::GLog::p(messages::Messages::get(messageClass(), "cleansed"));
	} else {
		// Java: GLog.i( Messages.get(this, "not_cleansed") );
		utils::GLog::i(
			messages::Messages::get(messageClass(), "not_cleansed"));
	}
}

// Java (:117-158).
bool ScrollOfRemoveCurse::uncurse(actors::hero::Hero* hero, Item& item) {
	return uncurse(hero, {&item});
}

bool ScrollOfRemoveCurse::uncurse(actors::hero::Hero* hero,
                                  std::initializer_list<Item*> items) {
	bool procced = false;
	for (Item* item : items) {
		if (item != nullptr) {
			item->cursedKnown = true;
			if (item->cursed) {
				procced = true;
				item->cursed = false;
			}
		}
		// Java's `item instanceof X` is false for null, kept by the guards.
		if (item != nullptr && item->isInstanceOf(kWeaponName)) {
			weapon::Weapon& w = static_cast<weapon::Weapon&>(*item);
			if (w.hasCurseEnchant()) {
				w.enchant(nullptr);
				procced = true;
			}
		}
		if (item != nullptr && item->isInstanceOf(kArmorName)) {
			armor::Armor& a = static_cast<armor::Armor&>(*item);
			if (a.hasCurseGlyph()) {
				a.inscribe(nullptr);
				procced = true;
			}
		}
		if (item != nullptr && item->isInstanceOf(kWandName)) {
			static_cast<wands::Wand&>(*item).updateLevel();
		}
	}

	if (procced) {
		if (hero != nullptr) {
			// hero.sprite.emitter().start(ShadowParticle.UP, ...) -- sprite
			// layer, unported (the sprite is null headless anyway).
			hero->updateHT(false);  // for ring of might
			Item::updateQuickslot();
		}
		Badges::validateClericUnlock();
	}

	return procced;
}

// Java InventoryScroll.doRead (:38-50) + ScrollOfRemoveCurse.doRead() (:52-78).
void ScrollOfRemoveCurse::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRemoveCurse::doRead: curUser is null (Java NPE'd at "
			"curUser.pos, ScrollOfRemoveCurse.java:57)");
	}

	// The adjacent TormentedSpirit check.
	actors::Char* spirit = nullptr;
	for (int32_t offset : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		actors::Char* const ch =
			actors::Actor::findChar(curUser->pos + offset);
		// -fno-rtti: TormentedSpirit has no isInstanceOf seam, but its
		// javaClassName() is the exact runtime class name (no subclass in
		// this tree), which is Java's instanceof for this check.
		if (ch != nullptr &&
		    std::strcmp(ch->javaClassName(), kTormentedSpiritName) == 0) {
			spirit = ch;
		}
	}

	if (spirit != nullptr) {
		// Java (:62): identify();
		Item::identify();
		// Java (:63): Sample.INSTANCE.play( Assets.Sounds.READ );
		watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
		// Java (:64): readAnimation();
		readAnimation();
		// Java (:66): new Flare( 6, 32 ).show( curUser.sprite, 2f ); -- VFX.
		if (curUser->buff(kDegradeName) != nullptr) {
			// Java (:69): Degrade.detach(curUser, Degrade.class);
			actors::buffs::Buff::detach(
				refOf(*curUser, "ScrollOfRemoveCurse::doRead"),
				kDegradeName);
		}
		// Java (:72): detach(curUser.belongings.backpack);
		const spd::Ref<Item> detached =
			detach(&curUser->belongings.backpack);
		(void)detached;
		// Java (:73): GLog.p( Messages.get(this, "spirit") );
		utils::GLog::p(messages::Messages::get(messageClass(), "spirit"));
		// Java (:74): spirit.cleanse();
		static_cast<actors::mobs::TormentedSpirit*>(spirit)->cleanse();
	} else {
		// Java (:76): super.doRead();
		InventoryScroll::doRead();
	}
}

// Java (:160-163).
int ScrollOfRemoveCurse::value() {
	return isKnown() ? 30 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfRemoveCurse::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfRemoveCurse::staticMessageClass() {
	static const messages::MessageClass kScrollOfRemoveCurseClass{
		kName, InventoryScroll::staticMessageClass()};
	return &kScrollOfRemoveCurseClass;
}

const messages::MessageClass* ScrollOfRemoveCurse::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfRemoveCurse::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryScroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfRemoveCurse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
	ScrollOfRemoveCurse);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
