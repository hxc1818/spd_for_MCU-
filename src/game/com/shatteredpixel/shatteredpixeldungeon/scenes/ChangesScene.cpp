// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.ChangesScene (SPN v4.0.3),
// implementation. ChangesScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeInfo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/Pixel_Dungeon_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChanges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChangesTabbed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_1_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_2_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_3_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_4_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_5_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_6_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_7_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_8_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_9_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v1_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v2_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v3_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v4_X_Changes.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

namespace changelist = ui::changelist;

using ui::changelist::ChangeInfo;
using ui::Icons;
using ui::RenderedTextBlock;
using ui::ScrollPane;
using ui::StyledButton;
using ui::TitleBackground;
using ui::Window;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::ColorBlock;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;
using watabou::noosa::ui::Component;

// Java: PixelScene.MIN_HEIGHT_FULL (not declared in the ported PixelScene.h).
constexpr float MIN_HEIGHT_FULL = 200.0f;

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene.h).
// The HAL has no system bars, cutouts or safe insets, so every edge is 0.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ): the
// RenderedTextBlock widget with Java's default zoom. PixelScene's C++ overload
// returns BitmapText, which lacks maxWidth()/bottom()/text(String).
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// wrapping label, with the icon(Image)/label(String) mutators ChangesScene uses.
// Defined out of line below because it is a private nested class.

// Java's anonymous `new ScrollPane(...) { onClick -> ChangeInfo.onClick }`.
class ChangesScrollPane : public ScrollPane {
public:
	explicit ChangesScrollPane(std::vector<spd::Ref<ChangeInfo>>* infos)
	    : ScrollPane(spd::makeRef<Component>()), infos_(infos) {}

	void onClick(float x, float y) override {
		for (const spd::Ref<ChangeInfo>& info : *infos_) {
			if (info->onClick(x, y)) {
				return;
			}
		}
	}

private:
	std::vector<spd::Ref<ChangeInfo>>* infos_;
};

// Java: Messages.get(ChangesScene.class, ...). The key is normalised to
// "<binary name minus package>.<key>" by Messages, so the class record only
// needs the binary name and its superclass chain.
const messages::MessageClass CHANGES_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.ChangesScene", nullptr};

}  // namespace

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// wrapping label, with the icon(Image)/label(String) mutators ChangesScene uses.
class ChangesScene::ChangeTitle : public Component {
public:
	ChangeTitle(spd::Ref<Image> icon, const std::string& label) {
		icon_ = icon;
		label_ = spd::makeRef<BitmapText>(label);
		if (icon_ != nullptr) add(icon_);
		add(label_);
	}

	void icon(spd::Ref<Image> value) {
		if (icon_ != nullptr) remove(icon_);
		icon_ = value;
		if (icon_ != nullptr) add(icon_);
		layout();
	}

	void label(const std::string& value) {
		label_->text(value);
		layout();
	}

	// Java IconTitle.reqWidth(): the natural width, not the assigned size.
	float reqWidth() const {
		const float icon = icon_ != nullptr ? icon_->width + 1 : 0;
		return icon + label_->width;
	}

protected:
	void layout() override {
		float pos = 0;
		if (icon_ != nullptr) {
			icon_->x = x_;
			icon_->y = y_ + (height_ - icon_->height) / 2.0f;
			PixelScene::align(icon_.get());
			pos = icon_->width + 1;
		}
		label_->setPixelSize(9);
		label_->maxWidth(static_cast<int>(width_ - pos));
		label_->measure();
		label_->x = x_ + pos;
		label_->y = y_ + (height_ - label_->height) / 2.0f;
		PixelScene::align(label_.get());
	}

private:
	spd::Ref<Image> icon_;
	spd::Ref<BitmapText> label_;
};

// Java: public static int changesSelected -- port-only out-of-line storage.
ChangesScene* ChangesScene::activeScene_ = nullptr;

spd::Ref<watabou::noosa::Scene> ChangesScene::createScene() {
	return spd::makeRef<ChangesScene>();
}

// Java: public void create()
void ChangesScene::create() {
	PixelScene::create();
	activeScene_ = this;

	// Java starts the title music here; the music asset pipeline is a seam.

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto bg = spd::makeRef<TitleBackground>(w, h);
	// background added later

	w = static_cast<int>(w - (insets.left + insets.right));
	h = static_cast<int>(h - (insets.top + insets.bottom));

	auto title = spd::makeRef<ChangeTitle>(
	    ui::get(Icons::CHANGES),
	    messages::Messages::get(&CHANGES_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left + (w - title->reqWidth()) / 2.0f,
	              insets.top + (20 - title->height()) / 2.0f);
	align(title.get());
	add(title);

	// SEAM: ExitButton is not ported; same corner, same role, 16x16.
	auto btnExit = StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "X", 8);
	btnExit->setRect(insets.left + w - 16, insets.top, 16, 16);
	btnExit->setOnClick(
	    []() { ShatteredPixelDungeon::switchNoFade(TitleScene::createScene); });
	add(btnExit);

	auto panel = Chrome::get(Chrome::Type::TOAST);

	const int pw =
	    135 + panel->marginLeft() + panel->marginRight() - 2;
	const int ph = h - 36;

	if (h >= MIN_HEIGHT_FULL && w >= 300) {
		panel->size(static_cast<float>(pw), static_cast<float>(ph));
		panel->x = insets.left + (w - pw) / 2.0f - pw / 2.0f - 1;
		panel->y = insets.top + 20;

		rightPanel_ = Chrome::get(Chrome::Type::TOAST);
		rightPanel_->size(static_cast<float>(pw), static_cast<float>(ph));
		rightPanel_->x = (w - pw) / 2.0f + pw / 2.0f + 1;
		rightPanel_->y = 20;
		add(rightPanel_);

		rightScroll_ = spd::makeRef<ScrollPane>(spd::makeRef<Component>());
		rightScroll_->init();
		add(rightScroll_);
		rightScroll_->setRect(
		    rightPanel_->x + rightPanel_->marginLeft(),
		    rightPanel_->y + rightPanel_->marginTop() - 1,
		    rightPanel_->innerWidth() + 2, rightPanel_->innerHeight() + 2);
		rightScroll_->scrollTo(0, 0);

		changeTitle_ = spd::makeRef<ChangeTitle>(
		    ui::get(Icons::CHANGES),
		    messages::Messages::get(&CHANGES_SCENE, "right_title").str());
		changeTitle_->setPos(0, 1);
		changeTitle_->setSize(static_cast<float>(pw), 20);
		rightScroll_->content()->add(changeTitle_);

		const std::string body =
		    messages::Messages::get(&CHANGES_SCENE, "right_body").str();

		changeBody_ = renderText(body, 6);
		changeBody_->maxWidth(pw - panel->marginHor());
		changeBody_->setPos(0, changeTitle_->bottom() + 2);
		rightScroll_->content()->add(changeBody_);
	} else {
		panel->size(static_cast<float>(pw), static_cast<float>(ph));
		panel->x = insets.left + (w - pw) / 2.0f;
		panel->y = insets.top + 20;
	}
	align(panel.get());
	add(panel);

	std::vector<spd::Ref<ChangeInfo>> changeInfos;

	// Java: if (Messages.lang() != Languages.ENGLISH) { ... }. The port's
	// language seam is a code string; English is "en".
	if (messages::Messages::languageCode() != "en") {
		auto langWarn = spd::makeRef<ChangeInfo>(
		    "", true,
		    messages::Messages::get(&CHANGES_SCENE, "lang_warn").str());
		langWarn->hardlight(0xFFFF00);  // CharSprite.WARNING is not ported
		changeInfos.push_back(langWarn);
	}

	switch (changesSelected) {
		case 0:
		default:
			changelist::v4_X_Changes::addAllChanges(changeInfos);
			break;
		case 1:
			changelist::v3_X_Changes::addAllChanges(changeInfos);
			break;
		case 2:
			changelist::v2_X_Changes::addAllChanges(changeInfos);
			break;
		case 3:
			changelist::v1_X_Changes::addAllChanges(changeInfos);
			break;
		case 4:
			changelist::v0_9_X_Changes::addAllChanges(changeInfos);
			break;
		case 5:
			changelist::v0_8_X_Changes::addAllChanges(changeInfos);
			break;
		case 6:
			changelist::v0_7_X_Changes::addAllChanges(changeInfos);
			break;
		case 7:
			changelist::v0_6_X_Changes::addAllChanges(changeInfos);
			break;
		case 8:
			changelist::v0_5_X_Changes::addAllChanges(changeInfos);
			changelist::v0_4_X_Changes::addAllChanges(changeInfos);
			changelist::v0_3_X_Changes::addAllChanges(changeInfos);
			changelist::v0_2_X_Changes::addAllChanges(changeInfos);
			changelist::v0_1_X_Changes::addAllChanges(changeInfos);
			changelist::Pixel_Dungeon_Changes::addAllChanges(changeInfos);
			break;
	}

	auto list = spd::makeRef<ChangesScrollPane>(&changeInfos);
	list->init();
	add(list);

	spd::Ref<Component> content = list->content();
	content->clear();

	float posY = 0;
	float nextPosY = 0;
	bool second = false;
	for (const spd::Ref<ChangeInfo>& info : changeInfos) {
		if (info->major) {
			posY = nextPosY;
			second = false;
			info->setRect(0, posY, panel->innerWidth(), 0);
			content->add(info);
			posY = nextPosY = info->bottom();
		} else {
			if (!second) {
				second = true;
				info->setRect(0, posY, panel->innerWidth() / 2.0f, 0);
				content->add(info);
				nextPosY = info->bottom();
			} else {
				second = false;
				info->setRect(panel->innerWidth() / 2.0f, posY,
				              panel->innerWidth() / 2.0f, 0);
				content->add(info);
				nextPosY = std::max(info->bottom(), nextPosY);
				posY = nextPosY;
			}
		}
	}

	content->setSize(panel->innerWidth(), std::ceil(posY));

	list->setRect(panel->x + panel->marginLeft(),
	              panel->y + panel->marginTop() - 1,
	              panel->innerWidth() + 2, panel->innerHeight() + 2);
	list->scrollTo(0, 0);

	float left = list->left() - 4.0f;

	if (changesSelected <= 3) {
		left = setupChangesSelectionButton(0, "v4.X", left, list->bottom(), 24);
		left = setupChangesSelectionButton(1, "v3.X", left, list->bottom(), 24);
		left = setupChangesSelectionButton(2, "v2.X", left, list->bottom(), 24);
		left = setupChangesSelectionButton(3, "v1.X", left, list->bottom(), 24);
		left = setupChangesSelectionButton(4, "PreRelease->", left,
		                                   list->bottom(), 53);
	} else {
		left = setupChangesSelectionButton(3, "<-Release", left,
		                                   list->bottom(), 40);
		left = setupChangesSelectionButton(4, "v0.9", left, list->bottom(), 22);
		left = setupChangesSelectionButton(5, "v0.8", left, list->bottom(), 22);
		left = setupChangesSelectionButton(6, "v0.7", left, list->bottom(), 22);
		left = setupChangesSelectionButton(7, "v0.6", left, list->bottom(), 22);
		left = setupChangesSelectionButton(8, "v0.5-", left, list->bottom(), 23);
	}

	addToBack(bg);

	fadeIn();
}

// Port-only counterpart of Java's implicit cleanup: the scene unregisters
// itself so showChangeInfo() stops routing to it.
void ChangesScene::destroy() {
	if (activeScene_ == this) activeScene_ = nullptr;
	PixelScene::destroy();
}

// Java: private float setupChangesSelectionButton( int idx, String text,
//                                                 float left, float top,
//                                                 float width )
float ChangesScene::setupChangesSelectionButton(int idx,
                                                const std::string& text,
                                                float left, float top,
                                                float width) {
	// Java subclasses StyledButton and overrides onClick; C++ installs the
	// callback instead, same body.
	auto button = StyledButton::create(Chrome::Type::GREY_BUTTON_TR, text, 8);
	button->setOnClick([idx]() {
		if (changesSelected != idx) {
			changesSelected = idx;
			ShatteredPixelDungeon::seamlessResetScene();
		}
	});
	if (changesSelected != idx) button->textColor(0xBBBBBB);
	button->setRect(left, top, width, changesSelected == idx ? 19 : 15);
	addToBack(button);
	return button->right() - 2;
}

// Java: private void updateChangesText( Image icon, String title,
//                                      String... messages )
void ChangesScene::updateChangesText(spd::Ref<Image> icon,
                                     const std::string& title,
                                     const std::vector<std::string>& messages) {
	if (changeTitle_ != nullptr) {
		changeTitle_->icon(icon);
		changeTitle_->label(title);
		changeTitle_->setPos(changeTitle_->left(), changeTitle_->top());

		std::string message;
		for (std::size_t i = 0; i < messages.size(); ++i) {
			message += messages[i];
			if (i + 1 != messages.size()) message += "\n\n";
		}
		changeBody_->text(message);
		rightScroll_->content()->setSize(rightScroll_->width(),
		                                changeBody_->bottom() + 2);
		rightScroll_->setSize(rightScroll_->width(), rightScroll_->height());
		rightScroll_->scrollTo(0, 0);
	} else {
		if (messages.size() == 1) {
			addToFront(spd::makeRef<changelist::WndChanges>(icon, title,
			                                               messages[0]));
		} else {
			addToFront(spd::makeRef<changelist::WndChangesTabbed>(
			    icon, title, messages));
		}
	}
}

// Java: public static void showChangeInfo( Image icon, String title,
//                                          String... messages )
void ChangesScene::showChangeInfo(spd::Ref<Image> icon,
                                  const std::string& title,
                                  const std::vector<std::string>& messages) {
	if (activeScene_ != nullptr) {
		activeScene_->updateChangesText(icon, title, messages);
		return;
	}
	watabou::noosa::Scene* scene = watabou::noosa::Game::scene();
	if (scene == nullptr) {
		// Java would NPE here; with no active scene there is nowhere to show
		// the window, so the port keeps it a no-op.
		return;
	}
	if (messages.size() == 1) {
		scene->addToFront(
		    spd::makeRef<changelist::WndChanges>(icon, title, messages[0]));
	} else {
		scene->addToFront(
		    spd::makeRef<changelist::WndChangesTabbed>(icon, title, messages));
	}
}

// Java: protected void onBackPressed()
void ChangesScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
