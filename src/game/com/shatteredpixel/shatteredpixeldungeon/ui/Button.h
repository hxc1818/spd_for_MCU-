// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Button
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Button.java
//
// Button is the interactive base class for every SPD button. It owns a
// PointerArea covering the component rectangle and a key listener that maps a
// bound GameAction to the same press/release/click hooks. Subclasses override
// the on* hooks (and keyAction) instead of handling raw input.
//
// The two Java-only pieces are M1 seams until their classes are ported:
// hover shows a Tooltip (hoverText) and a successful long click vibrates
// (SPDSettings.vibration()). Tooltip and SPDSettings do not exist in the C++
// tree yet, so hover keeps PointerArea's default behaviour and update() only
// performs the logical long-click transition.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Button : public watabou::noosa::ui::Component {
public:
	// Java: public static float longClick = 0.5f;
	inline static float longClick = 0.5f;

	Button() = default;
	// Unregisters the key listener even if destroy() was never called.
	~Button() override;

	void update() override;
	void destroy() override;

	void givePointerPriority();
	bool isPressed() const;

protected:
	spd::Ref<watabou::noosa::PointerArea> hotArea;
	bool pressed_ = false;
	float pressTime_ = 0.0f;

	void createChildren() override;
	void layout() override;

	virtual void onPointerDown() {}
	virtual void onPointerUp() {}
	virtual void onClick() {}
	virtual void onRightClick() {}
	virtual void onMiddleClick() {}
	virtual bool onLongClick() { return false; }
	virtual watabou::input::GameAction keyAction() {
		return watabou::input::GameAction::none();
	}

private:
	class HotArea;
	class ButtonKeyListener;

	spd::Ref<watabou::input::KeyEvent::Listener> keyListener_;
	bool initialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
