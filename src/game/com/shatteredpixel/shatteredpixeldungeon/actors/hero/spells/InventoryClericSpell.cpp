// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. InventoryClericSpell (SPN v4.0.3), implementation.
// InventoryClericSpell.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/InventoryClericSpell.h"

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"InventoryClericSpell";

}  // namespace

InventoryClericSpell::SelectItemHook InventoryClericSpell::selectItemHook =
	nullptr;

// Test seam (see the header).
void InventoryClericSpell::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:35-58).
void InventoryClericSpell::onCast(items::artifacts::HolyTome& tome,
                                 Hero& hero) {
	if (selectItemHook != nullptr) {
		selectItemHook(*this, tome, hero);
		return;
	}

	// Java's anonymous WndBag.ItemSelector (:36-57). A local class in a
	// member function keeps the enclosing class's access.
	class Selector : public windows::WndBag::ItemSelector {
	public:
		Selector(InventoryClericSpell& spell,
		         items::artifacts::HolyTome& tome, Hero& hero)
			: spell_(spell), tome_(tome), hero_(hero) {}

		std::string textPrompt() override {
			return spell_.inventoryPrompt().str();
		}

		const spd::Class* preferredBag() override {
			return spell_.preferredBag();
		}

		bool itemSelectable(spd::Ref<items::Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventoryClericSpell::Selector::itemSelectable: item is "
					"null (Java NPE'd in usableOnItem)");
			}
			return spell_.usableOnItem(*item);
		}

		void onSelect(spd::Ref<items::Item> item) override {
			spell_.onItemSelected(tome_, hero_, item.get());
		}

	private:
		InventoryClericSpell& spell_;
		items::artifacts::HolyTome& tome_;
		Hero& hero_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this, tome, hero));
}

// Java (:44-47).
spd::String InventoryClericSpell::textPrompt() {
	return inventoryPrompt();
}

// Java (:49-52).
bool InventoryClericSpell::itemSelectable(items::Item& item) {
	return usableOnItem(item);
}

// Java (:54-58).
void InventoryClericSpell::onSelect(items::artifacts::HolyTome& tome,
                                   Hero& hero, items::Item* item) {
	onItemSelected(tome, hero, item);
}

// Java (:60-62).
spd::String InventoryClericSpell::inventoryPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:64-66): null means no preference.
const spd::Class* InventoryClericSpell::preferredBag() {
	return nullptr;
}

// Java (:68-70): every item is usable by default.
bool InventoryClericSpell::usableOnItem(items::Item& item) {
	(void)item;
	return true;
}

const messages::MessageClass* InventoryClericSpell::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
