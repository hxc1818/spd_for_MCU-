// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// EquipableItem (SPN v4.0.3), implementation. EquipableItem.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
// MagicImmune has no C++ class in this build; the buff lookup is by name,
// exactly like every other buff query (-fno-rtti).
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

}  // namespace

int32_t EquipableItem::slotOfUnequipped = -1;

// Java's instance initializer (:44-46).
EquipableItem::EquipableItem() {
	bones = true;
}

// Java (:48-53).
spd::ArrayList<spd::String> EquipableItem::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(isEquipped(hero) ? AC_UNEQUIP : AC_EQUIP));
	return actions;
}

// Java (:55-65).
bool EquipableItem::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		// Java: if (!isIdentified() &&
		//   !Document.ADVENTURERS_GUIDE.isPageRead(Document.GUIDE_IDING))
		//     GameScene.flashForDocument(ADVENTURERS_GUIDE, GUIDE_IDING);
		if (!isIdentified() &&
		    !journal::Document::isPageRead(
		        journal::Document::ADVENTURERS_GUIDE,
		        journal::Document::GUIDE_IDING)) {
			scenes::GameScene::flashForDocument(
			    journal::Document::ADVENTURERS_GUIDE,
			    journal::Document::GUIDE_IDING);
		}
		return true;
	}
	return false;
}

// Java (:69-92).
void EquipableItem::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_EQUIP)) {
		// In addition to equipping itself, the item reassigns itself to the
		// quickslot: it leaves the inventory but stays with the hero.
		const spd::Ref<Item> self = selfRef();
		const int32_t slot = Dungeon::quickslot.getSlot(self);
		slotOfUnequipped = -1;
		doEquip(hero);
		if (slot != -1) {
			Dungeon::quickslot.setSlot(slot, self);
			updateQuickslot();
		} else if (slotOfUnequipped != -1 && !defaultAction().empty()) {
			// The item was not quickslotted, but the item it replaced as
			// equipped was: occupy the unequipped item's quickslot.
			Dungeon::quickslot.setSlot(slotOfUnequipped, self);
			updateQuickslot();
		}
	} else if (action.equals(AC_UNEQUIP)) {
		doUnequip(hero, true);
	}
}

// Java (:94-99).
void EquipableItem::doDrop(actors::hero::Hero* hero) {
	if (!isEquipped(hero) || doUnequip(hero, false, false)) {
		Item::doDrop(hero);
	}
}

// Java (:101-111).
void EquipableItem::cast(actors::hero::Hero* user, int32_t dst) {
	if (isEquipped(user)) {
		if (quantity_ == 1 && !doUnequip(user, false, false)) {
			return;
		}
	}
	Item::cast(user, dst);
}

// Java (:113-116).
void EquipableItem::equipCursed(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EquipableItem::equipCursed: hero is null (Java NPE'd at "
			"hero.sprite, EquipableItem.java:114)");
	}
	// hero.sprite.emitter().burst(ShadowParticle.CURSE, 6): a headless hero
	// has no sprite (Char::sprite policy) and the burst is pure VFX, so it is
	// skipped exactly when the scene is absent.
	if (hero->sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const emitter =
		        hero->sprite->emitter()) {
			emitter->burst(effects::particles::ShadowParticle::CURSE, 6);
		}
	}
	watabou::noosa::Sample::instance().play(Assets::Sounds::CURSED);
}

// Java (:118-120).
float EquipableItem::timeToEquip(actors::hero::Hero* hero) {
	(void)hero;
	return 1.0f;
}

// Java (:124-153). `collect` is also Item::collect's name -- Java resolves
// the call to the method, C++ needs the explicit this->.
bool EquipableItem::doUnequip(actors::hero::Hero* hero, bool collect,
                              bool single) {
	if (hero == nullptr) {
		// Java NPEs at hero.buff (cursed) or hero.spendAndNext; either way the
		// same dereference of a null hero, raised once here.
		spd::throwJavaException(
			"NullPointerException",
			"EquipableItem::doUnequip with a null hero (Java NPE'd at "
			"hero.buff, EquipableItem.java:127)");
	}

	if (cursed && hero->buff(kMagicImmuneName) == nullptr &&
	    (!hero->belongings.lostInventory() || keptThroughLostInventory())) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "unequip_cursed"));
		return false;
	}

	if (single) {
		hero->spendAndNext(timeToEquip(hero));
	} else {
		hero->spend(timeToEquip(hero));
	}

	const spd::Ref<Item> self = selfRef();
	slotOfUnequipped = Dungeon::quickslot.getSlot(self);

	// Temporarily keep this item so it can be collected.
	const bool wasKept = keptThoughLostInvent;
	keptThoughLostInvent = true;
	if (!collect || !this->collect(&hero->belongings.backpack)) {
		onDetach();
		Dungeon::quickslot.clearItem(self);
		updateQuickslot();
		if (collect) {
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"EquipableItem::doUnequip: Dungeon.level is null (Java "
					"NPE'd at Dungeon.level.drop, EquipableItem.java:148)");
			}
			// .sprite.drop() is the heap sprite, VFX only.
			(void)Dungeon::level->drop(self, hero->pos);
		}
	}
	keptThoughLostInvent = wasKept;

	return true;
}

// Java (:155-157).
bool EquipableItem::doUnequip(actors::hero::Hero* hero, bool collect) {
	return doUnequip(hero, collect, true);
}

// Java (:159).
void EquipableItem::activate(actors::Char* ch) {
	(void)ch;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* EquipableItem::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{kName, &kItemClass};
	return &kEquipableClass;
}

const messages::MessageClass* EquipableItem::messageClass() const {
	return staticMessageClass();
}

bool EquipableItem::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
