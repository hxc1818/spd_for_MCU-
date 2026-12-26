// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndVictoryCongrats.
// See WndVictoryCongrats.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndVictoryCongrats.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SupporterScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_VICTORY_CONGRATS = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndVictoryCongrats",
    nullptr};

}  // namespace

WndVictoryCongrats::WndVictoryCongrats() : Window() {
	const int width = scenes::PixelScene::landscape() ? 180 : 120;
	int height = 0;

	// Java: IconTitle title = new IconTitle( new ItemSprite(ItemSpriteSheet.AMULET),
	//                                         Messages.get(this, "title"));
	//       title.setRect( 0, 0, width, 0 ); add(title);
	spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
	    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::AMULET),
	    messages::Messages::get(&WND_VICTORY_CONGRATS, "title").str());
	title->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(title);

	spd::Ref<watabou::noosa::BitmapText> text =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_VICTORY_CONGRATS, "start_text")
	            .str(),
	        6);
	text->maxWidth(scenes::PixelScene::wrapWidth(*text, width));
	text->x = 0.0f;
	text->y = title->bottom() + 4.0f;
	add(text);

	height = static_cast<int>(text->y + text->heightScaled()) + 6;

	spd::Ref<watabou::noosa::Image> chalImg =
	    ui::get(ui::Icons::CHALLENGE_COLOR);
	chalImg->y = static_cast<float>(height);
	chalImg->x = (16.0f - chalImg->width) / 2.0f;
	scenes::PixelScene::align(chalImg.get());
	add(chalImg);

	spd::Ref<watabou::noosa::BitmapText> chalTxt =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_VICTORY_CONGRATS, "challenges")
	            .str(),
	        6);
	chalTxt->maxWidth(scenes::PixelScene::wrapWidth(*chalTxt, width - 16));
	chalTxt->x = 16.0f;
	chalTxt->y = static_cast<float>(height);
	add(chalTxt);

	if (chalTxt->heightScaled() > chalImg->height) {
		chalImg->y = chalImg->y +
		             (chalTxt->heightScaled() - chalImg->height) / 2.0f;
		scenes::PixelScene::align(chalImg.get());
	}

	height += static_cast<int>(
	              std::max(chalImg->height, chalTxt->heightScaled())) +
	          6;

	spd::Ref<sprites::ItemSprite> seedImg = spd::makeRef<sprites::ItemSprite>(
	    sprites::ItemSpriteSheet::SEED_SUNGRASS);
	seedImg->y = static_cast<float>(height);
	seedImg->x = (16.0f - seedImg->width) / 2.0f;
	scenes::PixelScene::align(seedImg.get());
	add(seedImg);

	spd::Ref<watabou::noosa::BitmapText> seedTxt =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_VICTORY_CONGRATS, "custom_seeds")
	            .str(),
	        6);
	seedTxt->maxWidth(scenes::PixelScene::wrapWidth(*seedTxt, width - 16));
	seedTxt->x = 16.0f;
	seedTxt->y = static_cast<float>(height);
	add(seedTxt);

	if (seedTxt->heightScaled() > seedImg->height) {
		seedImg->y = seedImg->y +
		             (seedTxt->heightScaled() - seedImg->height) / 2.0f;
		scenes::PixelScene::align(seedImg.get());
	}

	height +=
	    static_cast<int>(std::max(seedImg->height, seedTxt->heightScaled())) +
	    6;

	spd::Ref<watabou::noosa::Image> dailyImg = ui::get(ui::Icons::CALENDAR);
	dailyImg->hardlight(0.5f, 1.0f, 2.0f);
	dailyImg->y = static_cast<float>(height);
	dailyImg->x = (16.0f - dailyImg->width) / 2.0f;
	scenes::PixelScene::align(dailyImg.get());
	add(dailyImg);

	spd::Ref<watabou::noosa::BitmapText> dailyTxt =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_VICTORY_CONGRATS, "dailies").str(),
	        6);
	dailyTxt->maxWidth(scenes::PixelScene::wrapWidth(*dailyTxt, width - 16));
	dailyTxt->x = 16.0f;
	dailyTxt->y = static_cast<float>(height);
	add(dailyTxt);

	if (dailyTxt->heightScaled() > dailyImg->height) {
		dailyImg->y = dailyImg->y +
		              (dailyTxt->heightScaled() - dailyImg->height) / 2.0f;
		scenes::PixelScene::align(dailyImg.get());
	}

	height += static_cast<int>(
	              std::max(dailyImg->height, dailyTxt->heightScaled())) +
	          6;

	spd::Ref<watabou::noosa::BitmapText> finalTxt =
	    scenes::PixelScene::renderTextBlock(
	        (messages::Messages::get(&WND_VICTORY_CONGRATS, "thank_you") +
	         " " +
	         messages::Messages::get(&WND_VICTORY_CONGRATS,
	                                 "support_prompt"))
	            .str(),
	        6);
	finalTxt->maxWidth(scenes::PixelScene::wrapWidth(*finalTxt, width));
	finalTxt->x = 0.0f;
	finalTxt->y = static_cast<float>(height);
	add(finalTxt);

	height = static_cast<int>(finalTxt->y + finalTxt->heightScaled()) + 4;

	spd::Ref<ui::RedButton> btnSupport = ui::RedButton::create(
	    messages::Messages::get(&WND_VICTORY_CONGRATS, "support").str());
	btnSupport->icon(ui::get(ui::Icons::GOLD));
	// Java: ShatteredPixelDungeon.switchScene(SupporterScene). The port only
	// has switchNoFade; the destination is the same.
	btnSupport->setOnClick([]() {
		ShatteredPixelDungeon::switchNoFade(
		    &scenes::SupporterScene::createScene);
	});
	btnSupport->setRect(0.0f, static_cast<float>(height),
	                    static_cast<float>(width) / 2.0f, 18.0f);
	add(btnSupport);

	spd::Ref<ui::RedButton> btnClose = ui::RedButton::create(
	    messages::Messages::get(&WND_VICTORY_CONGRATS, "close").str());
	btnClose->icon(ui::get(ui::Icons::EXIT));
	btnClose->setOnClick([this]() { hide(); });
	btnClose->setRect(btnSupport->right() + 1.0f, static_cast<float>(height),
	                  static_cast<float>(width) / 2.0f - 1.0f, 18.0f);
	add(btnClose);

	resize(width, static_cast<int>(btnClose->bottom()));
}

void WndVictoryCongrats::onBackPressed() {
	// Do nothing.
}

namespace {

const bool kRegisteredWndVictoryCongrats =
	SPD_REGISTER_WINDOW(WndVictoryCongrats::JAVA_NAME, WndVictoryCongrats);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
