// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.StyledButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   StyledButton.java
//
// WHAT THIS IS: a Button skinned with a Chrome NinePatch, a BitmapText label
// and an optional Image icon. leftJustify pins the content to the left inner
// edge; multiline wraps the label to the available content width.
//
// M1 deviations from Java:
//   * Java's constructor builds the children directly. C++ cannot dispatch to
//     a virtual from a constructor, so createChildren() builds them and the
//     create() factory calls init() after construction (see Component.h).
//   * RenderedTextBlock is replaced by BitmapText, the port's text helper.
//   * Java plays Assets.Sounds.CLICK on pointer down. The sound asset pipeline
//     is not ported, so onPointerDown() plays placeholder sample id 0.
//
// NAME NOTE: Java has fields `text`/`icon` AND methods `text()`/`icon()`.
// C++ cannot have both, so the fields are `text_`/`icon_` and the methods keep
// Java's names.
#pragma once

#include <functional>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class StyledButton : public Button {
public:
	StyledButton(Chrome::Type type, const std::string& label, int size = 9);

	// Makes a fully initialised button: makeRef + init().
	static spd::Ref<StyledButton> create(Chrome::Type type,
	                                    const std::string& label, int size = 9);

	// Java: public boolean leftJustify = false; public boolean multiline;
	bool leftJustify = false;
	bool multiline = false;

	void setOnClick(std::function<void()> cb);

	// Java: public void enable( boolean value )
	void enable(bool value);

	// Java: public void text( String value ) / public String text()
	void text(const std::string& value);
	const std::string& text() const;

	// Java: public void textColor( int value )
	void textColor(int value);

	// Java: public void icon( Image icon ) / public Image icon()
	void icon(spd::Ref<watabou::noosa::Image> img);
	spd::Ref<watabou::noosa::Image> icon() const;

	// Java: public void alpha( float value ) / public float alpha()
	void alpha(float value);
	float alpha() const;

	float reqWidth() const;
	float reqHeight() const;

protected:
	Chrome::Type chromeType_;
	std::string initialLabel_;
	int textSize_ = 9;

	spd::Ref<watabou::noosa::NinePatch> bg;
	spd::Ref<watabou::noosa::BitmapText> text_;
	spd::Ref<watabou::noosa::Image> icon_;
	std::function<void()> clickCallback_;

	bool styledInitialized_ = false;

	void createChildren() override;
	void layout() override;

	void onPointerDown() override;
	void onPointerUp() override;
	void onClick() override;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
