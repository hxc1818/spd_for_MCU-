// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Alchemize (SPN v4.0.3), implementation. Alchemize.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Alchemize.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize";

Alchemize::SelectItemHook selectItemHook = nullptr;

}  // namespace

// Java's instance initializer (:47-52).
Alchemize::Alchemize() {
	talentChance = 1.0f / static_cast<float>(OUT_QUANTITY);
}

// Test seam (see Alchemize.h).
void Alchemize::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:57-59).
void Alchemize::onCast(actors::hero::Hero& hero) {
	(void)hero;
	selectItem();
}

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
void Alchemize::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}
	unportedMethod("Alchemize::selectItem",
	               "GameScene::selectItem and WndBag::ItemSelector");
}

// Java (:61-64).
int Alchemize::value() {
	return static_cast<int>(
		20 * (quantity() / static_cast<float>(OUT_QUANTITY)));
}

// Java (:66-69).
int Alchemize::energyVal() {
	return static_cast<int>(
		4 * (quantity() / static_cast<float>(OUT_QUANTITY)));
}

// Java (:108-110).
spd::String Alchemize::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:112-116).
bool Alchemize::itemSelectable(Item& item) {
	if (item.isInstanceOf(kName)) {
		return false;
	}
	if (item.energyVal() > 0) {
		return true;
	}
	// Shopkeeper.canSell(item) is unported. An item with no energy value might
	// still be sellable, so refuse instead of guessing "false".
	unportedMethod("Alchemize::itemSelectable", "Shopkeeper::canSell");
}

// Java (:118-127). The window is unported; its logic lives in
// consumeAlchemize().
void Alchemize::onSelect(Item* item) {
	if (item != nullptr) {
		// parentWnd = GameScene.selectItem(itemSelector) -- the WndBag parent
		// is UI-only. GameScene.show(new WndAlchemizeItem(item, parentWnd)) --
		// the window layer is unported.
		unportedMethod("Alchemize::onSelect",
		               "GameScene::show and WndAlchemizeItem");
	}
}

// Java WndAlchemizeItem.consumeAlchemize() (:232-254).
void Alchemize::consumeAlchemize() {
	if (curItem == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Alchemize::consumeAlchemize: curItem is null (Java NPE'd at "
			"curItem.quantity, Alchemize.java:234)");
	}
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Alchemize::consumeAlchemize: Dungeon.hero is null (Java NPE'd "
			"at Dungeon.hero.belongings, Alchemize.java:236)");
	}
	if (curItem->quantity() <= 1) {
		// detachAll is Item's ported (quickslot-aware) detach.
		curItem->detachAll(&Dungeon::hero->belongings.backpack);
	} else {
		curItem->detach(&Dungeon::hero->belongings.backpack);
		selectItem();
	}
	// Sample.INSTANCE.play(Assets.Sounds.TELEPORT) -- audio.
	// TODO: Catalog.countUse(getClass()) is not wired here yet (Catalog is
	// ported).
	if (curItem->isInstanceOf(kName) &&
	    Random::Float() < static_cast<Alchemize*>(curItem.get())->talentChance) {
		const spd::Class* const cls = spd::findClass(kName);
		if (cls != nullptr) {
			actors::hero::talent::onScrollUsed(
				*Dungeon::hero, Dungeon::hero->pos,
				static_cast<Alchemize*>(curItem.get())->talentFactor, cls);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Alchemize::javaClassName() const {
	return kName;
}

const messages::MessageClass* Alchemize::staticMessageClass() {
	static const messages::MessageClass kAlchemizeClass{
		kName, Spell::staticMessageClass()};
	return &kAlchemizeClass;
}

const messages::MessageClass* Alchemize::messageClass() const {
	return staticMessageClass();
}

bool Alchemize::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredAlchemize = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize",
	Alchemize);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
