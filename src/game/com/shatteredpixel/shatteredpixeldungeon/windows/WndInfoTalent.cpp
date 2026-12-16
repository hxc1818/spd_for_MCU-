// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTalent.
// See WndInfoTalent.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTalent.h"

#include <cmath>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

constexpr int GAP = 2;
constexpr int WIDTH_MIN = 120;
constexpr int WIDTH_MAX = 220;

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndInfoTalent::WndInfoTalent(actors::hero::Talent talent, int points,
                             spd::Ref<TalentButtonCallback> buttonCallback)
    : Window() {
	int width = WIDTH_MIN;

	// IconTitle titlebar = new IconTitle(); titlebar.icon(new TalentIcon(
	// talent)); -- both are ported now.
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->icon(spd::makeRef<ui::TalentIcon>(talent));
	std::string title =
	    messages::Messages::titleCase(actors::hero::talentTitle(talent))
	        .str();
	if (points > 0) {
		title += " +" + std::to_string(points);
	}
	titlebar->label(title, ui::Window::TITLE_COLOR);
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(titlebar);

	const bool metaDesc =
	    (buttonCallback && buttonCallback->metamorphDesc()) ||
	    (Dungeon::hero != nullptr &&
	     Dungeon::hero->metamorphedTalents.containsValue(talent));

	spd::Ref<watabou::noosa::BitmapText> txtInfo =
	    scenes::PixelScene::renderTextBlock(
	        actors::hero::talentDesc(talent, metaDesc).str(), 6);
	txtInfo->maxWidth(wrapWidth(*txtInfo, width));
	txtInfo->x = titlebar->left();
	txtInfo->y = titlebar->bottom() + 2.0f * static_cast<float>(GAP);
	add(txtInfo);

	while (scenes::PixelScene::landscape() &&
	       txtInfo->heightScaled() > 120.0f && width < WIDTH_MAX) {
		width += 20;
		txtInfo->maxWidth(wrapWidth(*txtInfo, width));
	}
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	resize(width,
	       static_cast<int>(txtInfo->y + txtInfo->heightScaled()) + GAP);

	if (buttonCallback) {
		spd::Ref<ui::RedButton> button =
		    ui::RedButton::create(buttonCallback->prompt());
		button->icon(ui::get(ui::Icons::TALENT));
		button->setOnClick([this, buttonCallback]() {
			// Java: super.onClick(); hide(); buttonCallback.call(). The port
			// runs the callback first: hide() destroys this window (and this
			// button) at once, and Java's GC is what keeps the receiver
			// alive there (the same ordering note as WndOptions).
			buttonCallback->call();
			hide();
		});
		button->setRect(0.0f,
		                txtInfo->y + txtInfo->heightScaled() +
		                    2.0f * static_cast<float>(GAP),
		                static_cast<float>(width), 18.0f);
		add(button);
		resize(width, static_cast<int>(button->bottom()) + 1);
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
