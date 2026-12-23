// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// InventoryStone (SPN v4.0.3), implementation. InventoryStone.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
// execute()'s hero.buff(MagicImmune.class); the buff is unported, so the
// exact name check can only answer null today (see Runestone.cpp).
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

}  // namespace

// Java (:90-122): the anonymous WndBag.ItemSelector, as a nested class so it
// can reach InventoryStone's protected/private members.
class InventoryStone::Selector : public windows::WndBag::ItemSelector {
public:
	explicit Selector(InventoryStone& stone) : stone_(&stone) {}

	std::string textPrompt() override {
		return stone_->inventoryTitle().str();
	}

	const spd::Class* preferredBag() override {
		return stone_->preferredBag;
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		// WndBag never offers a null entry; Java's usableOnItem(null) would
		// NPE, so a null is not selectable.
		return item != nullptr && stone_->usableOnItem(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		// Java's onSelect dispatches through the curItem static, which
		// InventoryStone::onSelect already reproduces exactly.
		stone_->onSelect(item.get());
	}

private:
	InventoryStone* stone_;
};

// Java (:39-41). Runestone's initializer already ran (stackable, THROW); this
// one only replaces the default action.
InventoryStone::InventoryStone() {
	defaultAction_ = spd::String(AC_USE);
}

// Java (:45-50).
spd::ArrayList<spd::String> InventoryStone::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Runestone::actions(hero);
	actions.add(spd::String(AC_USE));
	return actions;
}

// Java (:52-58).
void InventoryStone::execute(actors::hero::Hero* hero,
                             const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_USE)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"InventoryStone::execute(USE): hero is null (Java NPE'd at "
				"hero.buff, InventoryStone.java:55)");
		}
		if (hero->buff(kMagicImmuneName) == nullptr) {
			// curUser was set to hero by Item::execute above, exactly like
			// Java's super.execute.
			activate(curUser->pos);
		}
	}
}

// Java (:60-63).
void InventoryStone::activate(int32_t cell) {
	(void)cell;
	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:65-67).
void InventoryStone::directActivate() {
	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:92-95): the selector's textPrompt().
spd::String InventoryStone::textPrompt() {
	return inventoryTitle();
}

// Java (:102-105): the selector's itemSelectable(Item).
bool InventoryStone::itemSelectable(Item& item) {
	return usableOnItem(item);
}

// Java (:107-121): the selector's onSelect(Item). The instanceof guard is the
// -fno-rtti name check; a null curItem is Java's `null instanceof` (false).
void InventoryStone::onSelect(Item* item) {
	if (curItem == nullptr || !curItem->isInstanceOf(kName)) {
		return;
	}
	if (item != nullptr) {
		// Safe: isInstanceOf(kName) guarantees the object derives from
		// InventoryStone.
		static_cast<InventoryStone*>(curItem.get())->onItemSelected(*item);
	}
}

// Java (:84-86): every item is usable by default.
bool InventoryStone::usableOnItem(Item& item) const {
	(void)item;
	return true;
}

// Java (:69-76).
void InventoryStone::useAnimation() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"InventoryStone::useAnimation: curUser is null (Java NPE'd at "
			"curUser.spend, InventoryStone.java:70)");
	}
	curUser->spend(1.0f);
	curUser->busy();
	// Java: curUser.sprite.operate(curUser.pos); -- the sprite is null only in
	// the headless world.
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.READ); Invisibility.dispel();
	watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
	actors::buffs::Invisibility::dispel();
}

// Java (:78-80).
spd::String InventoryStone::inventoryTitle() {
	return messages::Messages::get(messageClass(), "inv_title");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* InventoryStone::javaClassName() const {
	return kName;
}

// Java chain: InventoryStone -> Runestone -> Item -> java.lang.Object.
const messages::MessageClass* InventoryStone::staticMessageClass() {
	static const messages::MessageClass kInventoryStoneClass{
		kName, Runestone::staticMessageClass()};
	return &kInventoryStoneClass;
}

const messages::MessageClass* InventoryStone::messageClass() const {
	return staticMessageClass();
}

bool InventoryStone::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// InventoryStone is abstract (onItemSelected is pure virtual), so it has no
// registry entry: the generator emits none for abstract classes.

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
