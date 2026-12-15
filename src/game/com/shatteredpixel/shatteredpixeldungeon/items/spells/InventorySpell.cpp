// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// InventorySpell (SPN v4.0.3), implementation. InventorySpell.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using items::unportedMethod;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.InventorySpell";
// onSelect()'s `curItem instanceof MagicalInfusion`: the class is named, not
// needed (no header include) -- isInstanceOf answers from its own chain.
const char* const kMagicalInfusionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion";

InventorySpell::SelectItemHook selectItemHook = nullptr;

}  // namespace

// Test seam (see InventorySpell.h).
void InventorySpell::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:26-28).
void InventorySpell::onCast(actors::hero::Hero& hero) {
	(void)hero;
	selectItem();
}

// Java (:44-47): the selector's textPrompt().
spd::String InventorySpell::textPrompt() {
	return inventoryTitle();
}

// Java (:49-52): the selector's itemSelectable(Item).
bool InventorySpell::itemSelectable(Item& item) {
	return usableOnItem(item);
}

// Java (:54-94): the selector's onSelect(Item).
void InventorySpell::onSelect(Item* item) {
	// Java: if (!(curItem instanceof InventorySpell)) return;
	// A null curItem is Java's `null instanceof` (false).
	if (curItem == nullptr || !curItem->isInstanceOf(kName)) {
		return;
	}
	InventorySpell* const selected =
		static_cast<InventorySpell*>(curItem.get());

	if (item != nullptr) {
		// Infusion opens a separate window that can be cancelled, so Java
		// does not detach it here.
		if (!curItem->isInstanceOf(kMagicalInfusionName)) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventorySpell::onSelect: curUser is null (Java NPE'd "
					"at curUser.belongings, InventorySpell.java:67)");
			}
			// curItem = detach(curUser.belongings.backpack): Item::detach ends
			// in the loud detachAll() stub at quantity 1, so the assignment is
			// skipped (see the header).
		}

		selected->onItemSelected(*item);

		if (!curItem->isInstanceOf(kMagicalInfusionName)) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventorySpell::onSelect: curUser is null (Java NPE'd "
					"at curUser.spend, InventorySpell.java:76)");
			}
			curUser->spend(1.0f);
			curUser->busy();
			// curUser.sprite.operate(curUser.pos) -- the sprite layer refuses
			// for a real sprite.
			if (curUser->sprite != nullptr) {
				unportedMethod("InventorySpell::onSelect(sprite.operate)",
				               "HeroSprite");
			}
			// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.
			actors::buffs::Invisibility::dispel();

			// Catalog.countUse(curItem.getClass()) -- Catalog is unported.
			if (Random::Float() < selected->talentChance) {
				const spd::Class* const cls =
					spd::findClass(selected->javaClassName());
				if (cls != nullptr) {
					actors::hero::talent::onScrollUsed(
						*curUser, curUser->pos, selected->talentFactor, cls);
				}
			}
		}
	}
}

// Java (:36-38): every item is usable by default.
bool InventorySpell::usableOnItem(Item& item) {
	(void)item;
	return true;
}

// Java (:30-32).
spd::String InventorySpell::inventoryTitle() {
	return messages::Messages::get(messageClass(), "inv_title");
}

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
void InventorySpell::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}
	unportedMethod("InventorySpell::selectItem",
	               "GameScene::selectItem and WndBag::ItemSelector");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* InventorySpell::javaClassName() const {
	return kName;
}

// Java chain: InventorySpell -> Spell -> Item -> java.lang.Object.
const messages::MessageClass* InventorySpell::staticMessageClass() {
	static const messages::MessageClass kInventorySpellClass{
		kName, Spell::staticMessageClass()};
	return &kInventorySpellClass;
}

const messages::MessageClass* InventorySpell::messageClass() const {
	return staticMessageClass();
}

bool InventorySpell::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

// InventorySpell is abstract (onItemSelected is pure virtual), so it has no
// registry entry.

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
