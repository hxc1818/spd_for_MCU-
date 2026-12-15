// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.OptionSlider
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   OptionSlider.java
//
// WHAT THIS IS: the abstract settings slider. It owns a half-transparent
// RED_BUTTON background, a title, min/max labels, a one-pixel track with one
// tick per value, a draggable NinePatch knob, and a PointerArea that maps the
// pointer position to the nearest tick and calls onChange() on release.
// Values are ints internally; subclasses interpret them as they like.
//
// M1 deviations from Java:
//   * Java's Component constructor calls the virtual createChildren(). C++
//     cannot dispatch to a virtual from a base constructor, so construction is
//     two-phase: build, then init() (see Component.h). This class is abstract,
//     so its own constructor cannot call init(); a concrete subclass calls it
//     once fully constructed.
//   * RenderedTextBlock is replaced by BitmapText, the port's text helper.
//     BitmapText measures in unscaled font pixels, so every Java width()/
//     height() read becomes widthScaled()/heightScaled().
//   * Java plays Assets.Sounds.CLICK when the pointer goes down. The sound
//     asset pipeline is not ported, so the pointer area plays placeholder
//     sample id 0 -- the same seam StyledButton uses.
//   * The concrete anonymous sliders in WndSettings/HeroSelectScene are not
//     ported: every one of them reads or writes SPDSettings, which in this
//     tree is only a stub exposing quickslotWaterskin (see SPDSettings.h).
//     This class is the complete base they will plug into.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class OptionSlider : public watabou::noosa::ui::Component {
public:
	// Java: public OptionSlider( String title, String minTxt, String maxTxt,
	//                            int minVal, int maxVal )
	// Parameters renamed: Java's names would shadow the members.
	OptionSlider(const std::string& titleText, const std::string& minText,
	             const std::string& maxText, int minValue, int maxValue);

	// Java: public int getSelectedValue()
	int getSelectedValue() const;

	// Java: public void setSelectedValue( int val )
	void setSelectedValue(int value);

	// Java: public void enable( boolean value )
	void enable(bool value);

protected:
	// Java: protected abstract void onChange();
	virtual void onChange() = 0;

	void createChildren() override;
	void layout() override;

private:
	class SliderArea;

	spd::Ref<watabou::noosa::PointerArea> pointerArea;

	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::BitmapText> minTxt;
	spd::Ref<watabou::noosa::BitmapText> maxTxt;

	// Values are expressed internally as ints, but they can easily be
	// interpreted as something else externally.
	int minVal = 0;
	int maxVal = 0;
	int selectedVal = 0;

	spd::Ref<watabou::noosa::NinePatch> sliderNode;
	spd::Ref<watabou::noosa::NinePatch> BG;
	spd::Ref<watabou::noosa::ColorBlock> sliderBG;
	std::vector<spd::Ref<watabou::noosa::ColorBlock>> sliderTicks;
	float tickDist = 0.0f;

	// Constructor arguments kept until createChildren() runs.
	std::string initialTitle_;
	std::string initialMin_;
	std::string initialMax_;

	bool initialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
