// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Tag
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.java
//
// WHAT THIS IS: the small coloured label attached to a mob or item. A TAG
// Chrome NinePatch is hard-lighted with the tag colour, can be mirrored with
// flip() for tags that hang off the right edge of a sprite, and flashes by
// fading from white back to its own colour (flash() + update()).
//
// NAME NOTE: Java's `lightness` field would hide the inherited
// Visual::lightness(float) method in C++, so the field is `lightness_`.
// Every other Java name is kept.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Tag : public Button {
public:
	// Java: public Tag( int color ) (:42-48)
	explicit Tag(int color);

	// Makes a fully initialised tag: makeRef + init().
	static spd::Ref<Tag> create(int color);

	// Java: public static int SIZE = 24; (:38)
	inline static int SIZE = 24;

	// Java: public void flash() (:75-77)
	void flash();

	// Java: public void flip( boolean value ) (:79-83)
	void flip(bool value);

	// Java: public void setColor( int color ) (:85-90)
	void setColor(int color);

	// Java: public void brightnessWithColor( float brightness ) (:92-95)
	void brightnessWithColor(float brightness);

	// Java: @Override public void update() (:97-111)
	void update() override;

protected:
	// Java: protected NinePatch bg;
	spd::Ref<watabou::noosa::NinePatch> bg;

	// Java: protected float lightness = 0; -- renamed, see NAME NOTE.
	float lightness_ = 0.0f;

	// Java: protected boolean flipped = false;
	bool flipped = false;

	void createChildren() override;
	void layout() override;
	void onClick() override;

private:
	// Java: private float r, g, b;
	float r = 0.0f;
	float g = 0.0f;
	float b = 0.0f;

	bool tagInitialized_ = false;

	// Java: this.r = (color >> 16) / 255f; ... -- the red channel keeps
	// Java's missing & 0xFF, exactly like Visual.hardlight(int).
	void setColorChannels(int color);
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
