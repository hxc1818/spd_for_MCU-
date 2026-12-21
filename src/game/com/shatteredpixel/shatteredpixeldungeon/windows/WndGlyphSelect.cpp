// SPD-MCU -- port of ScrollOfEnchantment$WndGlyphSelect.
// See WndGlyphSelect.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"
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
// needs from the item, so the temporary is safe (see WndEnchantSelect.h).
spd::Ref<sprites::ItemSprite> scrollIcon() {
	return spd::makeRef<sprites::ItemSprite>(
		spd::makeRef<exotic::ScrollOfEnchantment>().get());
}

std::string requireName(const spd::Ref<items::armor::Armor::Glyph>& glyph) {
	if (glyph == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndGlyphSelect: glyph is null (Java NPE'd at glyph.name())");
	}
	return glyph->name().str();
}

std::vector<std::string> optionLabels(
	const spd::Ref<items::armor::Armor::Glyph>& glyph1,
	const spd::Ref<items::armor::Armor::Glyph>& glyph2,
	const spd::Ref<items::armor::Armor::Glyph>& glyph3) {
	return std::vector<std::string>{
		requireName(glyph1), requireName(glyph2), requireName(glyph3),
		messages::Messages::get(scrollClass(), "cancel").str()};
}

// Java: the no-arg constructor's `glyphs[i]` (an NPE on a null array).
spd::Ref<items::armor::Armor::Glyph> savedGlyph(size_t index) {
	const std::vector<spd::Ref<items::armor::Armor::Glyph>>& saved =
		WndGlyphSelect::savedGlyphs();
	if (index >= saved.size() || saved[index] == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndGlyphSelect(): glyphs[%d] is null "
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
			"WndGlyphSelect::onSelect: curItem is null (Java NPE'd at "
			"((ScrollOfEnchantment)curItem).readAnimation())");
	}
	if (!cur->isInstanceOf(kScrollOfEnchantmentName)) {
		spd::throwJavaException(
			"ClassCastException",
			"WndGlyphSelect::onSelect: curItem is %s, not ScrollOfEnchantment",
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

// Java (:215-216).
spd::Ref<items::armor::Armor> WndGlyphSelect::arm_;
std::vector<spd::Ref<items::armor::Armor::Glyph>> WndGlyphSelect::glyphs_;

// Java (:223-239).
WndGlyphSelect::WndGlyphSelect(spd::Ref<items::armor::Armor> arm,
                               spd::Ref<items::armor::Armor::Glyph> glyph1,
                               spd::Ref<items::armor::Armor::Glyph> glyph2,
                               spd::Ref<items::armor::Armor::Glyph> glyph3)
	: WndOptions(scrollIcon(), scrollTitle(),
	             messages::Messages::get(scrollClass(), "armor").str(),
	             optionLabels(glyph1, glyph2, glyph3)) {
	arm_ = std::move(arm);
	glyphs_ = std::vector<spd::Ref<items::armor::Armor::Glyph>>{
		std::move(glyph1), std::move(glyph2), std::move(glyph3)};

	// Java: WndEnchantSelect.wep = null (the port clears the whole saved
	// selection; the restore path reads it back through the no-arg
	// constructors).
	WndEnchantSelect::clearSaved();

	// See WndEnchantSelect.cpp: rebuild the body so the hasInfo() override is
	// active (C++ does not dispatch to subclasses from base constructors).
	clearBody();
	layoutBody(bodyPos_,
	           messages::Messages::get(scrollClass(), "armor").str(),
	           optionLabels(glyphs_[0], glyphs_[1], glyphs_[2]));
}

// Java (:218-220): this(arm, glyphs[0], glyphs[1], glyphs[2]).
WndGlyphSelect::WndGlyphSelect()
	: WndGlyphSelect(savedArmor(), savedGlyph(0), savedGlyph(1),
	                 savedGlyph(2)) {}

const spd::Ref<items::armor::Armor>& WndGlyphSelect::savedArmor() {
	return arm_;
}

const std::vector<spd::Ref<items::armor::Armor::Glyph>>&
WndGlyphSelect::savedGlyphs() {
	return glyphs_;
}

void WndGlyphSelect::clearSaved() {
	arm_ = nullptr;
	glyphs_.clear();
}

// Java (:241-266).
void WndGlyphSelect::onSelect(int index) {
	if (index < 3) {
		if (arm_ == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndGlyphSelect::onSelect: arm is null (Java NPE'd at "
				"arm.inscribe)");
		}
		if (index < 0 || static_cast<size_t>(index) >= glyphs_.size() ||
		    glyphs_[static_cast<size_t>(index)] == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndGlyphSelect::onSelect: glyphs[%d] is null (Java NPE'd at "
				"arm.inscribe)",
				index);
		}
		arm_->inscribe(glyphs_[static_cast<size_t>(index)]);
		// Java: GLog.p(Messages.get(StoneOfEnchantment.class, "armor")).
		utils::GLog::p(messages::Messages::get(
		    items::stones::StoneOfEnchantment::staticMessageClass(), "armor"));
		readCurItemAnimation();
		// Java: Sample.INSTANCE.play(Assets.Sounds.READ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
		// Java: Enchanting.show(curUser, arm).
		effects::Enchanting::show(requireCurUser("WndGlyphSelect::onSelect"),
		                          *arm_);
	} else {
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<WndConfirmCancel>());
	}
}

// Java (:255-258).
bool WndGlyphSelect::hasInfo(int index) {
	return index < 3;
}

// Java (:260-266).
void WndGlyphSelect::onInfo(int index) {
	if (index < 0 || static_cast<size_t>(index) >= glyphs_.size() ||
	    glyphs_[static_cast<size_t>(index)] == nullptr) {
		spd::throwJavaException(
			"NullPointerException", "WndGlyphSelect::onInfo: glyphs[%d] is null",
			index);
	}
	const spd::Ref<items::armor::Armor::Glyph>& glyph =
		glyphs_[static_cast<size_t>(index)];
	scenes::GameScene::show(spd::makeRef<WndTitledMessage>(
		ui::get(ui::Icons::INFO),
		messages::Messages::titleCase(glyph->name()).str(),
		glyph->desc().str()));
}

// Java (:268-271).
void WndGlyphSelect::onBackPressed() {
	// Java: do nothing, the reader has to cancel.
}

namespace {

// Java: PixelScene.restoreWindows() calls
// Reflection.newInstanceUnhandled(WndGlyphSelect.class); when the saved
// selection is gone the no-arg constructor NPEs at `glyphs[i]` and the catch
// block eats the exception, restoring nothing. C++ has no exceptions, so the
// registered factory reports the same outcome as null (restoreWindows then
// adds nothing) and logs the caught failure instead.
spd::Ref<ui::Window> restoreWndGlyphSelect() {
	const std::vector<spd::Ref<items::armor::Armor::Glyph>>& saved =
		WndGlyphSelect::savedGlyphs();
	if (saved.size() < 3 || saved[0] == nullptr || saved[1] == nullptr ||
	    saved[2] == nullptr) {
		std::fprintf(stderr,
		             "[window-restore] WndGlyphSelect: saved glyphs missing; "
		             "restoring nothing\n");
		return nullptr;
	}
	return spd::makeRef<WndGlyphSelect>();
}

const bool kRegisteredWndGlyphSelect =
	scenes::PixelScene::registerWindowFactory(WndGlyphSelect::JAVA_NAME,
	                                          &restoreWndGlyphSelect);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
