// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.IconTitle (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   IconTitle.java
//
// WHAT THIS IS: a small title bar -- a 16x16 icon on the left, a hardlighted
// text label to its right (vertically centred when the icon is taller), and an
// optional health bar underneath the label. reqWidth() reports the natural
// width for callers that size a window around it.
//
// PORT NOTES
//   * Component's Java constructor runs createChildren(); C++ cannot dispatch
//     to a virtual from a constructor, so every constructor calls init() once
//     the object is fully constructed (the HealthBar convention).
//   * RenderedTextBlock is used directly instead of the PixelScene BitmapText
//     seam: the block's maxWidth/height/alignment are exactly the Java API.
//   * Java's Image.width()/height() include scale; the port uses
//     widthScaled()/heightScaled() for the same numbers.
//   * IconTitle(Item)/IconTitle(Heap) use ItemSprite::view, which is ported.
#pragma once

#include <limits>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class IconTitle : public watabou::noosa::ui::Component {
public:
	IconTitle();

	// Java: public IconTitle( Item item )
	explicit IconTitle(spd::Ref<items::Item> item);

	// Java: public IconTitle( Heap heap ) -- a reference, not an owner.
	explicit IconTitle(items::Heap& heap);

	// Java: public IconTitle( Image icon, String label )
	IconTitle(spd::Ref<watabou::noosa::Image> icon, const std::string& label);

	// Java: public Image imIcon is protected; the port keeps the same
	// protected access for subclasses that tint it.
	spd::Ref<watabou::noosa::Image> imIcon;

	// Java: public void icon( Image icon )
	void icon(spd::Ref<watabou::noosa::Image> iconArg);

	// Java: public void label( String label )
	void label(const std::string& labelArg);
	// Java: public void label( String label, int color )
	void label(const std::string& labelArg, int color);

	// Port-only: Java's WndStory reaches the package-visible tfLabel and calls
	// invert() (WndStory.java:81). C++ protected access does not extend to the
	// same package, so the operation is forwarded here.
	void invertLabel();

	// Java: public void color( int color )
	void color(int color);

	// Java: public float alpha() / public void alpha( float value )
	float alpha() const;
	void alpha(float value);

	// Java: public void health( float value )
	void health(float value);

	// Java: public float reqWidth()
	float reqWidth() const;

protected:
	spd::Ref<ui::RenderedTextBlock> tfLabel;
	spd::Ref<ui::HealthBar> healthBar_;

	void createChildren() override;
	void layout() override;

private:
	// Java: private static final float FONT_SIZE = 9; GAP = 2;
	static constexpr int FONT_SIZE = 9;
	static constexpr float GAP = 2.0f;

	// Java: private float healthLvl = Float.NaN;
	float healthLvl_ = std::numeric_limits<float>::quiet_NaN();

	// Two-phase construction guard (see the header note).
	bool initialized_ = false;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
