// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHardNotification.
// See WndHardNotification.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHardNotification.h"

#include <cmath>
#include <string>
#include <utility>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndHardNotification::WndHardNotification(
    spd::Ref<watabou::noosa::ui::Component> titlebar,
    const std::string& message, const std::string& btnMessageText, int time)
    : WndTitledMessage(std::move(titlebar), message) {
	timeLeft = static_cast<double>(time);
	btnMessage = btnMessageText;

	btnOkay = ui::RedButton::create(btnMessage + " (" + std::to_string(time) +
	                                ")");
	btnOkay->setOnClick([this]() {
		buttonPressed();
		hide();
	});
	btnOkay->setRect(0.0f,
	                 static_cast<float>(height_) +
	                     static_cast<float>(GAP),
	                 static_cast<float>(width_), 16.0f);
	btnOkay->enable(false);
	add(btnOkay);

	resize(width_, static_cast<int>(btnOkay->bottom()));
}

WndHardNotification::WndHardNotification(
    spd::Ref<watabou::noosa::Image> icon, const std::string& title,
    const std::string& message, const std::string& btnMessageText, int time)
    // Java: this(new IconTitle(icon, title), message, btnMessage, time);
    : WndHardNotification(spd::makeRef<IconTitle>(std::move(icon), title),
                          message, btnMessageText, time) {}

void WndHardNotification::update() {
	WndTitledMessage::update();

	incTime += watabou::noosa::Game::elapsed;
	if (timeLeft <= 0.0 && !btnOkay->active) {
		btnOkay->enable(true);
		btnOkay->text(btnMessage);
	} else if (timeLeft > 0.0 && incTime >= 1.0f) {
		timeLeft -= static_cast<double>(incTime);
		incTime = 0.0f;
		const int remaining = static_cast<int>(std::ceil(timeLeft));
		btnOkay->text(btnMessage + " (" + std::to_string(remaining) + ")");
		btnOkay->enable(false);
	}
}

void WndHardNotification::onBackPressed() {
	if (timeLeft <= 0.0) {
		WndTitledMessage::onBackPressed();
	}
}

void WndHardNotification::buttonPressed() {
	// nothing by default
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
