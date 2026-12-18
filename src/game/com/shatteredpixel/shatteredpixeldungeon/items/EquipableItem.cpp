// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// EquipableItem (SPN v4.0.3), implementation. EquipableItem.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";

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

// Java (:69-92). GameScene.cancel() is rendering-only; the rest is the
// quickslot/doEquip work.
void EquipableItem::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_EQUIP)) {
		unportedMethod("EquipableItem::execute(EQUIP)",
		               "Dungeon.quickslot and doEquip (Hero/Belongings)");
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
	(void)hero;
	unportedMethod("EquipableItem::equipCursed",
	               "Hero::sprite, ShadowParticle and Sample");
}

// Java (:118-120).
float EquipableItem::timeToEquip(actors::hero::Hero* hero) {
	(void)hero;
	return 1.0f;
}

// Java (:124-153).
bool EquipableItem::doUnequip(actors::hero::Hero* hero, bool collect,
                              bool single) {
	(void)collect;
	(void)single;
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EquipableItem::doUnequip with a null hero (Java NPE'd at "
			"hero.buff, EquipableItem.java:127)");
	}
	unportedMethod("EquipableItem::doUnequip",
	               "Hero, Belongings, MagicImmune, quickslot, Bag and "
	               "Level::drop");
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
