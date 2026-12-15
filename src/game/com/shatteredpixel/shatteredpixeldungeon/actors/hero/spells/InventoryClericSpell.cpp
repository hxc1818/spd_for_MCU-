// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. InventoryClericSpell (SPN v4.0.3), implementation.
// InventoryClericSpell.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/InventoryClericSpell.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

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
	unportedMethod("InventoryClericSpell::onCast",
	               "GameScene::selectItem and WndBag");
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
