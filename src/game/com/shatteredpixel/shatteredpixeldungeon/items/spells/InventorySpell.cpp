// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// InventorySpell (SPN v4.0.3), implementation. InventorySpell.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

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
			curItem = detach(&curUser->belongings.backpack);
		}
		if (curItem == nullptr) {
			// Java NPE'd at the cast below (detach never returns null there).
			spd::throwJavaException(
				"NullPointerException",
				"InventorySpell::onSelect: curItem is null after detach "
				"(InventorySpell.java:90)");
		}
		InventorySpell* const selected =
			static_cast<InventorySpell*>(curItem.get());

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
			// Java: (curUser.sprite).operate(curUser.pos);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(curUser->pos);
			}
			// Java: Sample.INSTANCE.play(Assets.Sounds.READ);
			watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
			actors::buffs::Invisibility::dispel();

			// Java: Catalog.countUse(curItem.getClass());
			const spd::Class* const cls =
				spd::findClass(selected->javaClassName());
			if (cls != nullptr) {
				journal::Catalog::countUse(cls);
			}
			// Java: if (Random.Float() < ((Spell)curItem).talentChance)
			//           Talent.onScrollUsed(...);
			// The draw always happens (Java always draws); the talent call
			// needs the registry entry, which a -fno-rtti miss leaves null.
			const float talentRoll = Random::Float();
			if (talentRoll < selected->talentChance && cls != nullptr) {
				actors::hero::talent::onScrollUsed(
					*curUser, curUser->pos, selected->talentFactor, cls);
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

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI; the
// real WndBag adapter forwards to the plain selector methods.
void InventorySpell::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}

	// Java's anonymous WndBag.ItemSelector (:56-107). A local class in a
	// member function keeps the enclosing class's access (preferredBag).
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(InventorySpell& spell) : spell_(spell) {}

		std::string textPrompt() override { return spell_.textPrompt().str(); }

		const spd::Class* preferredBag() override {
			return spell_.preferredBag;
		}

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventorySpell::Selector::itemSelectable: item is null "
					"(Java NPE'd in usableOnItem)");
			}
			return spell_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override {
			spell_.onSelect(item.get());
		}

	private:
		InventorySpell& spell_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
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
