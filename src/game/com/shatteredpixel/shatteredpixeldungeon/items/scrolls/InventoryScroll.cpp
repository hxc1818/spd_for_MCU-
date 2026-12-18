// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// InventoryScroll (SPN v4.0.3), implementation. InventoryScroll.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
// onSelect()'s `curItem instanceof ScrollOfUpgrade`: the class is named, not
// needed (no header include) -- isInstanceOf answers from its own chain.
const char* const kScrollOfUpgradeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";

InventoryScroll::SelectItemHook selectItemHook = nullptr;

}  // namespace

// Java (:36).
bool InventoryScroll::identifiedByUse = false;

// Test seam (see InventoryScroll.h).
void InventoryScroll::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:38-50).
void InventoryScroll::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"InventoryScroll::doRead: curUser is null (Java NPE'd at "
				"curUser.belongings, InventoryScroll.java:43)");
		}
		curItem = detach(&curUser->belongings.backpack);
		identifiedByUse = true;
	} else {
		identifiedByUse = false;
	}

	selectItem();
}

// Java (:52-54) + WndConfirmCancel (:56-83).
void InventoryScroll::confirmCancelation() {
	class WndConfirmCancel : public windows::WndOptions {
	public:
		explicit WndConfirmCancel(InventoryScroll& scroll)
		    : WndOptions(
		          spd::makeRef<sprites::ItemSprite>(&scroll),
		          messages::Messages::titleCase(scroll.name()).str(),
		          messages::Messages::get(scroll.messageClass(), "warning")
		              .str(),
		          std::vector<std::string>{
		              messages::Messages::get(scroll.messageClass(), "yes")
		                  .str(),
		              messages::Messages::get(scroll.messageClass(), "no")
		                  .str()}),
		      scroll_(scroll) {}

		// Java: public void onBackPressed() {} -- intentionally empty.
		void onBackPressed() override {}

	protected:
		void onSelect(int index) override {
			scroll_.onCancelSelected(index);
		}

	private:
		InventoryScroll& scroll_;
	};

	scenes::GameScene::show(spd::makeRef<WndConfirmCancel>(*this));
}

// Java WndConfirmCancel.onSelect (:66-77).
void InventoryScroll::onCancelSelected(int32_t index) {
	switch (index) {
	case 0:
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"InventoryScroll::onCancelSelected: curUser is null (Java "
				"NPE'd at curUser.spendAndNext, InventoryScroll.java:69)");
		}
		curUser->spendAndNext(TIME_TO_READ);
		identifiedByUse = false;
		break;
	case 1:
		selectItem();
		break;
	default:
		// Java's switch has no default: nothing happens.
		break;
	}
}

// Java (:92-95): the selector's textPrompt().
spd::String InventoryScroll::textPrompt() {
	return inventoryTitle();
}

// Java (:110-113): the selector's itemSelectable(Item).
bool InventoryScroll::itemSelectable(Item& item) {
	return usableOnItem(item);
}

// Java (:115-147): the selector's onSelect(Item).
void InventoryScroll::onSelect(Item* item) {
	// Java: if (!(curItem instanceof InventoryScroll)) return;
	// A null curItem is Java's `null instanceof` (false).
	if (curItem == nullptr || !curItem->isInstanceOf(kName)) {
		return;
	}
	InventoryScroll* const self =
		static_cast<InventoryScroll*>(curItem.get());

	if (item != nullptr) {
		// SoU opens a separate window that can be cancelled, so Java does not
		// detach it here.
		if (!identifiedByUse && !curItem->isInstanceOf(kScrollOfUpgradeName)) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventoryScroll::onSelect: curUser is null (Java NPE'd at "
					"curUser.belongings, InventoryScroll.java:128)");
			}
			curItem = detach(&curUser->belongings.backpack);
		}
		self->onItemSelected(*item);

		if (!curItem->isInstanceOf(kScrollOfUpgradeName)) {
			// readAnimation(): Scroll's loud stub for Invisibility.dispel,
			// HeroSprite, Catalog and Talent. Guarded like the sibling
			// scrolls: a headless hero has no sprite, a real sprite refuses.
			if (curUser != nullptr && curUser->sprite != nullptr) {
				self->readAnimation();
			}
			// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.
		}
	} else if (identifiedByUse && !self->anonymous) {
		self->confirmCancelation();
	} else if (self->anonymous) {
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"InventoryScroll::onSelect: curUser is null (Java NPE'd at "
				"curUser.spendAndNext, InventoryScroll.java:143)");
		}
		curUser->spendAndNext(TIME_TO_READ);
	}
}

// Java (:91-93): every item is usable by default.
bool InventoryScroll::usableOnItem(Item& item) {
	(void)item;
	return true;
}

// Java (:85-87): private String inventoryTitle().
spd::String InventoryScroll::inventoryTitle() {
	return messages::Messages::get(messageClass(), "inv_title");
}

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI in tests;
// otherwise the real WndBag flow opens (a null scene simply opens nothing).
void InventoryScroll::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}

	// Java's anonymous WndBag.ItemSelector (:97-147). A local class in a
	// member function keeps the enclosing class's access (preferredBag).
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(InventoryScroll& scroll) : scroll_(scroll) {}

		std::string textPrompt() override {
			return scroll_.textPrompt().str();
		}

		const spd::Class* preferredBag() override {
			return scroll_.preferredBag;
		}

		bool itemSelectable(spd::Ref<items::Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"InventoryScroll::Selector::itemSelectable: item is null "
					"(Java NPE'd in usableOnItem)");
			}
			return scroll_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<items::Item> item) override {
			scroll_.onSelect(item.get());
		}

	private:
		InventoryScroll& scroll_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* InventoryScroll::javaClassName() const {
	return kName;
}

// Java chain: InventoryScroll -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* InventoryScroll::staticMessageClass() {
	static const messages::MessageClass kInventoryScrollClass{
		kName, Scroll::staticMessageClass()};
	return &kInventoryScrollClass;
}

const messages::MessageClass* InventoryScroll::messageClass() const {
	return staticMessageClass();
}

bool InventoryScroll::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// InventoryScroll is abstract (onItemSelected is pure virtual), so it has no
// registry entry: the generator emits none for abstract classes.

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
