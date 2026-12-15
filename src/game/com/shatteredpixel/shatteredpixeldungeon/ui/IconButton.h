// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.IconButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   IconButton.java
//
// WHAT THIS IS: a Button whose whole content is one Image icon, centred in the
// button rectangle, brightened while the pointer is held down and dimmed when
// the button is disabled.
//
// M1 deviations from Java:
//   * Java's constructors run createChildren() through Button's constructor
//     chain. C++ cannot dispatch to a virtual from a constructor, so
//     createChildren() builds the children and create() calls init() after
//     construction (see Component.h).
//   * Java plays Assets.Sounds.CLICK on pointer down. The sound asset pipeline
//     is not ported, so onPointerDown() plays placeholder sample id 0 -- the
//     same seam StyledButton uses.
//
// NAME NOTE: Java has the field `icon` AND the methods `icon()`. C++ cannot
// have both, so the field is `icon_` and the methods keep Java's name. The
// setter parameter is `img` (Java: `icon`) because a parameter may not shadow
// the method.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class IconButton : public Button {
public:
	IconButton() = default;
	// Java: public IconButton( Image icon )
	explicit IconButton(spd::Ref<watabou::noosa::Image> img);

	// Makes a fully initialised button: makeRef + init().
	static spd::Ref<IconButton> create(
	    spd::Ref<watabou::noosa::Image> img = nullptr);

	// Java: public void enable( boolean value )
	void enable(bool value);

	// Java: public void icon( Image icon ) / public Image icon()
	void icon(spd::Ref<watabou::noosa::Image> img);
	spd::Ref<watabou::noosa::Image> icon() const;

protected:
	// Java: protected Image icon;
	spd::Ref<watabou::noosa::Image> icon_;

	void createChildren() override;
	void layout() override;

	void onPointerDown() override;
	void onPointerUp() override;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
