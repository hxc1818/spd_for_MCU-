// SPD-MCU -- port of the nested windows of ScrollOfEnchantment.
// See WndEnchantSelect.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

namespace exotic = items::scrolls::exotic;

const char* const kScrollOfEnchantmentName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfEnchantment";

const messages::MessageClass* scrollClass() {
	return exotic::ScrollOfEnchantment::staticMessageClass();
}

// Java: Messages.titleCase(new ScrollOfEnchantment().name()).
std::string scrollTitle() {
	const spd::Ref<exotic::ScrollOfEnchantment> scroll =
		spd::makeRef<exotic::ScrollOfEnchantment>();
	return messages::Messages::titleCase(scroll->name()).str();
}

// Java: new ItemSprite(new ScrollOfEnchantment()). The sprite copies what it
// needs from the item, so the temporary is safe (see the header).
spd::Ref<sprites::ItemSprite> scrollIcon() {
	return spd::makeRef<sprites::ItemSprite>(
		spd::makeRef<exotic::ScrollOfEnchantment>().get());
}

std::string requireName(
	const spd::Ref<items::weapon::Weapon::Enchantment>& enchantment) {
	if (enchantment == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndEnchantSelect: enchantment is null (Java NPE'd at "
			"enchantment.name())");
	}
	return enchantment->name().str();
}

std::vector<std::string> optionLabels(
	const spd::Ref<items::weapon::Weapon::Enchantment>& ench1,
	const spd::Ref<items::weapon::Weapon::Enchantment>& ench2,
	const spd::Ref<items::weapon::Weapon::Enchantment>& ench3) {
	return std::vector<std::string>{
		requireName(ench1), requireName(ench2), requireName(ench3),
		messages::Messages::get(scrollClass(), "cancel").str()};
}

// Java: the no-arg constructor's `enchantments[i]` (an NPE on a null array).
spd::Ref<items::weapon::Weapon::Enchantment> savedEnchantment(size_t index) {
	const std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>& saved =
		WndEnchantSelect::savedEnchantments();
	if (index >= saved.size() || saved[index] == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndEnchantSelect(): enchantments[%d] is null "
			"(PixelScene.restoreWindows)",
			static_cast<int>(index));
	}
	return saved[index];
}

// Java: ((ScrollOfEnchantment)curItem).readAnimation().
void readCurItemAnimation() {
	const spd::Ref<items::Item> cur = exotic::ScrollOfEnchantment::currentItem();
	if (cur == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndEnchantSelect::onSelect: curItem is null (Java NPE'd at "
			"((ScrollOfEnchantment)curItem).readAnimation())");
	}
	if (!cur->isInstanceOf(kScrollOfEnchantmentName)) {
		spd::throwJavaException(
			"ClassCastException",
			"WndEnchantSelect::onSelect: curItem is %s, not "
			"ScrollOfEnchantment",
			cur->javaClassName());
	}
	static_cast<exotic::ScrollOfEnchantment*>(cur.get())->readAnimation();
}

// Java reads curUser directly; a null one is the NPE Enchanting.show() would
// hit.
actors::hero::Hero& requireCurUser(const char* where) {
	actors::hero::Hero* const user = exotic::ScrollOfEnchantment::currentUser();
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: curUser is null (Java NPE'd at curUser)", where);
	}
	return *user;
}

}  // namespace

// Java (:153-154).
spd::Ref<items::weapon::Weapon> WndEnchantSelect::wep_;
std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>
	WndEnchantSelect::enchantments_;

// Java (:161-177).
WndEnchantSelect::WndEnchantSelect(
	spd::Ref<items::weapon::Weapon> wep,
	spd::Ref<items::weapon::Weapon::Enchantment> ench1,
	spd::Ref<items::weapon::Weapon::Enchantment> ench2,
	spd::Ref<items::weapon::Weapon::Enchantment> ench3)
	: WndOptions(scrollIcon(), scrollTitle(),
	             messages::Messages::get(scrollClass(), "weapon").str(),
	             optionLabels(ench1, ench2, ench3)) {
	wep_ = std::move(wep);
	enchantments_ = std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>{
		std::move(ench1), std::move(ench2), std::move(ench3)};

	// Java: WndGlyphSelect.arm = null (the port clears the whole saved
	// selection; the restore path reads it back through the no-arg
	// constructors).
	WndGlyphSelect::clearSaved();

	// Java's WndOptions constructor dispatches to layoutBody(), which calls
	// the overridden hasInfo(). C++ cannot dispatch to a subclass from a base
	// constructor, so rebuild the body now that the dynamic type is complete.
	clearBody();
	layoutBody(bodyPos_,
	           messages::Messages::get(scrollClass(), "weapon").str(),
	           optionLabels(enchantments_[0], enchantments_[1],
	                        enchantments_[2]));
}

// Java (:157-159): this(wep, enchantments[0], enchantments[1],
// enchantments[2]).
WndEnchantSelect::WndEnchantSelect()
	: WndEnchantSelect(savedWeapon(), savedEnchantment(0),
	                    savedEnchantment(1), savedEnchantment(2)) {}

const spd::Ref<items::weapon::Weapon>& WndEnchantSelect::savedWeapon() {
	return wep_;
}

const std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>&
WndEnchantSelect::savedEnchantments() {
	return enchantments_;
}

void WndEnchantSelect::clearSaved() {
	wep_ = nullptr;
	enchantments_.clear();
}

// Java (:179-204).
void WndEnchantSelect::onSelect(int index) {
	if (index < 3) {
		if (wep_ == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndEnchantSelect::onSelect: wep is null (Java NPE'd at "
				"wep.enchant)");
		}
		if (index < 0 ||
		    static_cast<size_t>(index) >= enchantments_.size() ||
		    enchantments_[static_cast<size_t>(index)] == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndEnchantSelect::onSelect: enchantments[%d] is null (Java "
				"NPE'd at wep.enchant)",
				index);
		}
		wep_->enchant(enchantments_[static_cast<size_t>(index)]);
		// Java: GLog.p(Messages.get(StoneOfEnchantment.class, "weapon")).
		utils::GLog::p(messages::Messages::get(
		    items::stones::StoneOfEnchantment::staticMessageClass(),
		    "weapon"));
		readCurItemAnimation();
		// Java: Sample.INSTANCE.play(Assets.Sounds.READ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
		// Java: Enchanting.show(curUser, wep).
		effects::Enchanting::show(requireCurUser("WndEnchantSelect::onSelect"),
		                          *wep_);
	} else {
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<WndConfirmCancel>());
	}
}

// Java (:193-196).
bool WndEnchantSelect::hasInfo(int index) {
	return index < 3;
}

// Java (:198-204).
void WndEnchantSelect::onInfo(int index) {
	if (index < 0 || static_cast<size_t>(index) >= enchantments_.size() ||
	    enchantments_[static_cast<size_t>(index)] == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndEnchantSelect::onInfo: enchantments[%d] is null", index);
	}
	const spd::Ref<items::weapon::Weapon::Enchantment>& enchantment =
		enchantments_[static_cast<size_t>(index)];
	scenes::GameScene::show(spd::makeRef<WndTitledMessage>(
		ui::get(ui::Icons::INFO),
		messages::Messages::titleCase(enchantment->name()).str(),
		enchantment->desc().str()));
}

// Java (:206-209).
void WndEnchantSelect::onBackPressed() {
	// Java: do nothing, the reader has to cancel.
}

// ---------------------------------------------------------------------------
// WndConfirmCancel (:275-306).
// ---------------------------------------------------------------------------

// Java (:277-283).
WndConfirmCancel::WndConfirmCancel()
	: WndOptions(
	      scrollIcon(), scrollTitle(),
	      messages::Messages::get(scrollClass(), "cancel_warn").str(),
	      std::vector<std::string>{
	          messages::Messages::get(scrollClass(), "cancel_warn_yes").str(),
	          messages::Messages::get(scrollClass(), "cancel_warn_no").str()}) {}

// Java (:302-305).
void WndConfirmCancel::onBackPressed() {
	// Java: do nothing.
}

// Java (:285-300).
void WndConfirmCancel::onSelect(int index) {
	WndOptions::onSelect(index);
	if (index == 1) {
		if (WndEnchantSelect::savedWeapon() != nullptr) {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<WndEnchantSelect>());
		} else {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<WndGlyphSelect>());
		}
	} else {
		WndEnchantSelect::clearSaved();
		WndGlyphSelect::clearSaved();
	}
}

namespace {

// Java: PixelScene.restoreWindows() calls
// Reflection.newInstanceUnhandled(WndEnchantSelect.class); when the saved
// selection is gone the no-arg constructor NPEs at `enchantments[i]` and the
// catch block eats the exception, restoring nothing. C++ has no exceptions, so
// the registered factory reports the same outcome as null (restoreWindows then
// adds nothing) and logs the caught failure instead.
spd::Ref<ui::Window> restoreWndEnchantSelect() {
	const std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>& saved =
		WndEnchantSelect::savedEnchantments();
	if (saved.size() < 3 || saved[0] == nullptr || saved[1] == nullptr ||
	    saved[2] == nullptr) {
		std::fprintf(stderr,
		             "[window-restore] WndEnchantSelect: saved enchantments "
		             "missing; restoring nothing\n");
		return nullptr;
	}
	return spd::makeRef<WndEnchantSelect>();
}

const bool kRegisteredWndEnchantSelect =
	scenes::PixelScene::registerWindowFactory(
		WndEnchantSelect::JAVA_NAME, &restoreWndEnchantSelect);
const bool kRegisteredWndConfirmCancel =
	SPD_REGISTER_WINDOW(WndConfirmCancel::JAVA_NAME, WndConfirmCancel);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
