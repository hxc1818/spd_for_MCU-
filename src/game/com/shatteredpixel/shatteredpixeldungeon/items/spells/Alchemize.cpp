// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Alchemize (SPN v4.0.3), implementation. Alchemize.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Alchemize.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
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

using items::unportedMethod;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize";

Alchemize::SelectItemHook selectItemHook = nullptr;

}  // namespace

// Java's instance initializer (:47-52).
Alchemize::Alchemize() {
	image_ = sprites::ItemSpriteSheet::ALCHEMIZE;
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

	// Java's anonymous WndBag.ItemSelector (:117-138).
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(Alchemize& spell) : spell_(spell) {}

		std::string textPrompt() override { return spell_.textPrompt().str(); }

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Alchemize::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return spell_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override {
			spell_.onSelect(item.get());
		}

	private:
		Alchemize& spell_;
	};

	// Java keeps the returned WndBag as parentWnd; the port's onSelect() still
	// refuses at WndAlchemizeItem, so the window is not stored.
	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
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
	return actors::mobs::npcs::Shopkeeper::canSell(item) || item.energyVal() > 0;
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
	// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT);
	watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
	// Java: Catalog.countUse(getClass()) -- getClass() is WndAlchemizeItem
	// (the window), which is unported; Catalog has no window category.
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
