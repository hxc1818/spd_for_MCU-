// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSupportPrompt.
// See WndSupportPrompt.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSupportPrompt.h"

#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_SUPPORT_PROMPT = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSupportPrompt",
    nullptr};

// Java: Messages.get(SupporterScene.class, ...). SupporterScene is ported but
// its message chain is file-local there, so the same chain is spelled here.
const messages::MessageClass GROUP = {"com.watabou.noosa.Group", nullptr};
const messages::MessageClass SCENE = {"com.watabou.noosa.Scene", &GROUP};
const messages::MessageClass PIXEL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", &SCENE};
const messages::MessageClass SUPPORTER_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.SupporterScene",
    &PIXEL_SCENE};

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndSupportPrompt::WndSupportPrompt() : Window() {
	const int width = scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	// Java: IconTitle title = new IconTitle(Icons.get(Icons.SHPX),
	//     Messages.get(WndSupportPrompt.class, "title"));
	spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
	    ui::get(ui::Icons::SHPX),
	    messages::Messages::get(&WND_SUPPORT_PROMPT, "title").str());
	title->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(title);

	std::string message =
	    messages::Messages::get(&WND_SUPPORT_PROMPT, "intro").str();
	message += "\n\n" +
	           messages::Messages::get(&SUPPORTER_SCENE, "patreon_msg").str();
	if (!messages::Messages::languageCode().equals("en")) {
		message += "\n" + messages::Messages::get(&SUPPORTER_SCENE,
		                                          "patreon_english")
		                        .str();
	}
	message += "\n- Evan";

	spd::Ref<watabou::noosa::BitmapText> text =
	    scenes::PixelScene::renderTextBlock(message, 6);
	text->maxWidth(wrapWidth(*text, width));
	text->x = title->left();
	text->y = title->bottom() + 4.0f;
	add(text);

	// Java: new RedButton(Messages.get(SupporterScene.class,
	//                                  "supporter_link")).
	spd::Ref<ui::RedButton> link = ui::RedButton::create(
	    messages::Messages::get(&SUPPORTER_SCENE, "supporter_link").str());
	link->setOnClick([this]() {
		// TODO: ShatteredPixelDungeon.platform.openURI(link) is not ported.
		// The tracking-code URL from Java:
		// https://www.patreon.com/ShatteredPixel?utm_source=shatteredpd
		//   &utm_medium=supporter_prompt&utm_campaign=ingame_link
		SPDSettings::supportNagged(true);
		ui::Window::hide();
	});
	link->setRect(0.0f, text->y + text->heightScaled() + 4.0f,
	              static_cast<float>(width), 18.0f);
	add(link);

	spd::Ref<ui::RedButton> close = ui::RedButton::create(
	    messages::Messages::get(&WND_SUPPORT_PROMPT, "close").str());
	close->setOnClick([this]() {
		SPDSettings::supportNagged(true);
		ui::Window::hide();
	});
	close->setRect(0.0f, link->bottom() + 2.0f, static_cast<float>(width),
	               18.0f);
	add(close);

	resize(width, static_cast<int>(close->bottom()));
}

void WndSupportPrompt::hide() {
	// Do nothing: the window has to be closed via one of the buttons.
}

namespace {

const bool kRegisteredWndSupportPrompt =
	SPD_REGISTER_WINDOW(WndSupportPrompt::JAVA_NAME, WndSupportPrompt);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
