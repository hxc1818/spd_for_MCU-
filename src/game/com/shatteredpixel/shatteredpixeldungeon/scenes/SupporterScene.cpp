// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.SupporterScene (SPN v4.0.3),
// implementation. SupporterScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SupporterScene.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using ui::Icons;
using ui::RenderedTextBlock;
using ui::StyledButton;
using ui::TitleBackground;
using ui::Window;
using watabou::noosa::Camera;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;
using watabou::noosa::ui::Component;

// Java: private static final int BTN_HEIGHT = 22; GAP = 2; (:44-45)
constexpr float BTN_HEIGHT = 22.0f;
constexpr float GAP = 2.0f;

// Java: Messages.get(SupporterScene.class, ...). The key is normalised to
// "<binary name minus package>.<key>" by Messages, so the class record only
// needs the binary name and its superclass chain.
const messages::MessageClass GROUP = {"com.watabou.noosa.Group", nullptr};
const messages::MessageClass SCENE = {"com.watabou.noosa.Scene", &GROUP};
const messages::MessageClass PIXEL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", &SCENE};
const messages::MessageClass SUPPORTER_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.SupporterScene",
    &PIXEL_SCENE};

// Java: PixelScene.getCommonInsets() (not declared in the ported
// PixelScene.h). The HAL has no system bars, cutouts or safe insets.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// TODO(platform): ShatteredPixelDungeon.platform.openURI(url) is not ported.
void openURI(const std::string& url) {
	spd::javaLog("SupporterScene: openURI(%s)", url.c_str());
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ).
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// SEAM: ui.ExitButton is not ported. A StyledButton in the same corner keeps
// the same 20x20 footprint and the same switch-to-title role.
spd::Ref<StyledButton> makeExitButton() {
	return StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "X", 8);
}

// windows::IconTitle (the real port of Java's title bar) is used below.

// Java: private static class SupporterMessage extends Component (:117-162).
class SupporterMessage : public Component {
public:
	SupporterMessage() {
		bg_ = Chrome::get(Chrome::Type::GREY_BUTTON_TR);
		add(bg_);

		std::string message =
		    messages::Messages::get(&SUPPORTER_SCENE, "intro").str();
		message += "\n\n" +
		           messages::Messages::get(&SUPPORTER_SCENE, "patreon_msg").str();
		if (messages::Messages::languageCode() != "en") {
			message += "\n" + messages::Messages::get(
			                       &SUPPORTER_SCENE, "patreon_english")
			                       .str();
		}
		message += "\n\n- Evan";

		text_ = renderText(message, 6);
		add(text_);

		icon_ = ui::get(Icons::SHPX);
		add(icon_);
	}

protected:
	// Java: @Override protected void layout() (:143-160)
	void layout() override {
		bg_->x = x_;
		bg_->y = y_;

		text_->maxWidth(static_cast<int>(width_) - bg_->marginHor());
		text_->setPos(x_ + bg_->marginLeft(), y_ + bg_->marginTop() + 1);

		icon_->y = text_->bottom() - icon_->heightScaled() + 4;
		icon_->x = x_ + 25;

		height_ = (text_->bottom() + 3) - y_;

		height_ += bg_->marginBottom();

		bg_->size(width_, height_);
	}

private:
	spd::Ref<NinePatch> bg_;
	spd::Ref<RenderedTextBlock> text_;
	spd::Ref<Image> icon_;
};

}  // namespace

spd::Ref<watabou::noosa::Scene> SupporterScene::createScene() {
	return spd::makeRef<SupporterScene>();
}

// Java: public void create() (:47-110)
void SupporterScene::create() {
	PixelScene::create();

	if (uiCamera != nullptr) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;
	const watabou::utils::RectF insets = commonInsets();

	const int elementWidth = landscape() ? 202 : 120;

	auto BG = spd::makeRef<TitleBackground>(w, h);
	add(BG);

	w = static_cast<int>(w - (insets.right + insets.left));
	h = static_cast<int>(h - (insets.top + insets.bottom));

	auto btnExit = makeExitButton();
	btnExit->setRect(insets.left + w - 20.0f, insets.top, 20, 20);
	add(btnExit);

	auto title = spd::makeRef<windows::IconTitle>(
	    ui::get(Icons::GOLD),
	    messages::Messages::get(&SUPPORTER_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left + (w - title->reqWidth()) / 2.0f,
	              insets.top + (20 - title->height()) / 2.0f);
	align(title.get());
	add(title);

	auto msg = spd::makeRef<SupporterMessage>();
	msg->setSize(static_cast<float>(elementWidth), 0);
	add(msg);

	auto link = StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&SUPPORTER_SCENE, "supporter_link").str());
	link->setOnClick([]() {
		std::string url = "https://www.patreon.com/ShatteredPixel";
		// Tracking codes, so that the website knows where this pageview came
		// from.
		url += "?utm_source=shatteredpd";
		url += "&utm_medium=supporter_page";
		url += "&utm_campaign=ingame_link";
		openURI(url);
	});
	link->icon(ui::get(Icons::GOLD));
	link->textColor(Window::TITLE_COLOR);
	link->setSize(static_cast<float>(elementWidth), BTN_HEIGHT);
	add(link);

	const float elementHeight = msg->height() + BTN_HEIGHT + GAP;

	const float top = insets.top + 16 + (h - 16 - elementHeight) / 2.0f;
	const float left = insets.left + (w - elementWidth) / 2.0f;

	msg->setPos(left, top);
	align(msg.get());

	link->setPos(left, msg->bottom() + GAP);
	align(link.get());
}

// Java: protected void onBackPressed() (:112-115)
void SupporterScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
