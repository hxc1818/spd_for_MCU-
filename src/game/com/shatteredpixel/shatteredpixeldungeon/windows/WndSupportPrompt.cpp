// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSupportPrompt.
// See WndSupportPrompt.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSupportPrompt.h"

#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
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

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndSupportPrompt::WndSupportPrompt() : Window() {
	const int width = scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	// IconTitle(Icons.get(Icons.SHPX), title): the icon is dropped.
	spd::Ref<TextTitleBar> title = spd::makeRef<TextTitleBar>(
	    messages::Messages::get(&WND_SUPPORT_PROMPT, "title").str());
	title->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(title);

	std::string message =
	    messages::Messages::get(&WND_SUPPORT_PROMPT, "intro").str();
	// TODO: SupporterScene is not ported, so its "patreon_msg" and (for
	// non-English) "patreon_english" messages cannot be looked up.
	// message += "\n\n" + Messages.get(SupporterScene.class, "patreon_msg");
	if (!messages::Messages::languageCode().equals("en")) {
		// message += "\n" + Messages.get(SupporterScene.class,
		//                                 "patreon_english");
	}
	message += "\n- Evan";

	spd::Ref<watabou::noosa::BitmapText> text =
	    scenes::PixelScene::renderTextBlock(message, 6);
	text->maxWidth(wrapWidth(*text, width));
	text->x = title->left();
	text->y = title->bottom() + 4.0f;
	add(text);

	// TODO: SupporterScene's "supporter_link" message is unavailable; the
	// English key is used through the class-less lookup.
	spd::Ref<ui::RedButton> link = ui::RedButton::create(
	    messages::Messages::get("windows.WndSupportPrompt.supporter_link")
	        .str());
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

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
