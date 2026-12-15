// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHardNotification
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndHardNotification.java
//
// WHAT THIS IS: a titled message with an OK button that is disabled for a
// countdown, so the player cannot dismiss it immediately. Back is ignored
// until the countdown ends. Subclasses override buttonPressed() to react to
// the OK.
//
// PORT NOTES
//   * Game.elapsed is the frame delta, so update() counts down exactly like
//     Java's.
//   * The (Image icon, ...) constructor keeps the text path: IconTitle is not
//     ported, so the icon is dropped (see WndTitledMessage.h).
//   * btnOkay is protected (Java's field is package-private) so subclasses can
//     observe the countdown.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndHardNotification : public WndTitledMessage {
public:
	WndHardNotification(spd::Ref<watabou::noosa::ui::Component> titlebar,
	                    const std::string& message,
	                    const std::string& btnMessageText, int time);

	// Java: WndHardNotification( Image icon, String title, ... )
	// SEAM: the icon is not drawn because IconTitle is not ported.
	WndHardNotification(spd::Ref<watabou::noosa::Image> icon,
	                    const std::string& title,
	                    const std::string& message,
	                    const std::string& btnMessageText, int time);

	void update() override;
	void onBackPressed() override;

	virtual void buttonPressed();

protected:
	spd::Ref<ui::RedButton> btnOkay;

private:
	double timeLeft = 0.0;
	std::string btnMessage;
	float incTime = 0.0f;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
