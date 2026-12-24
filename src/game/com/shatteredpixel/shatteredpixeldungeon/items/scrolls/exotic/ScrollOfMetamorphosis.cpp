// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfMetamorphosis (SPN v4.0.3), implementation.
// ScrollOfMetamorphosis.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMetamorphosis";

}  // namespace

bool ScrollOfMetamorphosis::identifiedByUse = false;
ScrollOfMetamorphosis::ChooseHook ScrollOfMetamorphosis::chooseHook = nullptr;

// Java's instance initializer (:55-60).
ScrollOfMetamorphosis::ScrollOfMetamorphosis() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_METAMORPH;
	// icon = ItemSpriteSheet.Icons.SCROLL_METAMORPH -- unported asset id.
	talentFactor = 2.0f;
}

// Test seam (see the header).
void ScrollOfMetamorphosis::setChooseHookForTest(ChooseHook hook) {
	chooseHook = hook;
}

// Java (:64-74).
void ScrollOfMetamorphosis::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfMetamorphosis::doRead: curUser is null (Java NPE'd "
				"at curUser.belongings, ScrollOfMetamorphosis.java:68)");
		}
		// curItem = detach(curUser.belongings.backpack): skipped, no Backpack
		// Bag (the sibling scrolls' policy).
		identifiedByUse = true;
	} else {
		identifiedByUse = false;
	}

	if (chooseHook != nullptr) {
		chooseHook(*this);
	} else {
		// Java: GameScene.show(new WndMetamorphChoose()).
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<
		        windows::WndMetamorphChoose>());
	}
}

// Java (:76-90).
void ScrollOfMetamorphosis::onMetamorph(actors::hero::Talent oldTalent,
                                        actors::hero::Talent newTalent) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMetamorphosis::onMetamorph: curUser is null (Java NPE'd "
			"at curUser.sprite, ScrollOfMetamorphosis.java:81)");
	}

	if (curItem != nullptr && curItem->isInstanceOf(kName)) {
		if (curUser->sprite != nullptr) {
			static_cast<ScrollOfMetamorphosis*>(curItem.get())
				->readAnimation();
		}
		// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.
	}
	// curUser.sprite.emitter().start(Speck.CHANGE, 0.2f, 10) -- VFX.
	// Transmuting.show(curUser, oldTalent, newTalent) -- VFX.
	(void)oldTalent;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMetamorphosis::onMetamorph: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.hasTalent, ScrollOfMetamorphosis.java:85)");
	}
	if (Dungeon::hero->hasTalent(newTalent)) {
		actors::hero::talent::onTalentUpgraded(*Dungeon::hero, newTalent);
	}
}

// Java (:92-120): GameScene.show(new WndOptions(...)).
void ScrollOfMetamorphosis::confirmCancelation(ui::Window* chooseWindow,
                                               bool byID) {
	class WndConfirmCancel : public windows::WndOptions {
	public:
		WndConfirmCancel(ScrollOfMetamorphosis& scroll, ui::Window* chooseWindow,
		                 bool byID)
		    : WndOptions(
		          spd::makeRef<sprites::ItemSprite>(&scroll),
		          messages::Messages::titleCase(scroll.name()).str(),
		          byID ? messages::Messages::get(
		                     InventoryScroll::staticMessageClass(), "warning")
		                     .str()
		               : messages::Messages::get(
		                     scroll.messageClass(), "cancel_warn")
		                     .str(),
		          std::vector<std::string>{
		              messages::Messages::get(
		                  InventoryScroll::staticMessageClass(), "yes")
		                  .str(),
		              messages::Messages::get(
		                  InventoryScroll::staticMessageClass(), "no")
		                  .str()}),
		      scroll_(scroll), chooseWindow_(chooseWindow) {}

		// Java: public void onBackPressed() {} -- intentionally empty.
		void onBackPressed() override {}

	protected:
		void onSelect(int index) override {
			scroll_.onCancelSelected(index, chooseWindow_);
		}

	private:
		ScrollOfMetamorphosis& scroll_;
		ui::Window* chooseWindow_;
	};

	scenes::GameScene::show(
		spd::makeRef<WndConfirmCancel>(*this, chooseWindow, byID));
}

// Java WndOptions.onSelect (:104-114).
void ScrollOfMetamorphosis::onCancelSelected(int32_t index,
                                             ui::Window* chooseWindow) {
	switch (index) {
	case 0:
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfMetamorphosis::onCancelSelected: curUser is null "
				"(Java NPE'd at curUser.spendAndNext, "
				"ScrollOfMetamorphosis.java:108)");
		}
		curUser->spendAndNext(TIME_TO_READ);
		identifiedByUse = false;
		if (chooseWindow != nullptr) {
			chooseWindow->hide();
		}
		break;
	case 1:
		// Java: do nothing.
		break;
	default:
		break;
	}
}

// Port-only (see the header): the standalone windows are Java's nested
// classes and read Item's protected statics plus identifiedByUse.
spd::Ref<Item> ScrollOfMetamorphosis::currentItem() {
	return curItem;
}

actors::hero::Hero* ScrollOfMetamorphosis::currentUser() {
	return curUser;
}

bool ScrollOfMetamorphosis::identifiedByUseNow() {
	return identifiedByUse;
}

void ScrollOfMetamorphosis::clearIdentifiedByUse() {
	identifiedByUse = false;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfMetamorphosis::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfMetamorphosis::staticMessageClass() {
	static const messages::MessageClass kScrollOfMetamorphosisClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfMetamorphosisClass;
}

const messages::MessageClass* ScrollOfMetamorphosis::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfMetamorphosis::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfMetamorphosis = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMetamorphosis",
	ScrollOfMetamorphosis);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
