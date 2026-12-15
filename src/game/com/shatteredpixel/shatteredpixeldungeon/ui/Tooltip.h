// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Tooltip
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   Tooltip.java
//
// WHAT THIS IS: a small floating label anchored to another Component. It owns
// a TOAST_TR_HEAVY NinePatch background and a text block, sizes itself from
// the text plus the chrome margins, fades in while it is alive, and kills
// itself as soon as its target is removed, hidden, deactivated or moved.
//
// M1 deviations from Java:
//   * Java's Component constructor calls the virtual createChildren(). C++
//     cannot dispatch to a virtual from a base constructor, so the leaf
//     constructor calls init() once the object is fully constructed (guarded,
//     so a later explicit init() is harmless). See Component.h.
//   * RenderedTextBlock is replaced by BitmapText, the port's text helper.
//     BitmapText wraps in unscaled font pixels, so the Java maxWidth (world
//     pixels) is divided by the text scale before being handed over.
//   * Java's field `parent` hides Gizmo.parent; C++ forbids that shadowing, so
//     the target is `parentComponent_`.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Tooltip : public watabou::noosa::ui::Component {
public:
	Tooltip(watabou::noosa::ui::Component* target, const std::string& msg,
	        int maxWidth);

	// Java: public static void resetLastUsedTime()
	static void resetLastUsedTime();

	void update() override;

protected:
	spd::Ref<watabou::noosa::NinePatch> bg;
	spd::Ref<watabou::noosa::BitmapText> text;

	void createChildren() override;
	void layout() override;

private:
	// Java: private Component parent; -- renamed, Gizmo already has `parent`.
	watabou::noosa::ui::Component* parentComponent_ = nullptr;
	// Java: private RectF parentDims;
	watabou::utils::RectF parentDims_;

	bool initialized_ = false;

	// Java: private static float tooltipAlpha = -5f;
	//        private static float lastUsedTime = -1;
	inline static float tooltipAlpha = -5.0f;
	inline static float lastUsedTime = -1.0f;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
