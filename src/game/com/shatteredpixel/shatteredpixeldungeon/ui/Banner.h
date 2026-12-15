// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Banner
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   Banner.java
//
// WHAT THIS IS: a full-screen announcement image (game over, boss slain, ...)
// with a three-phase life: FADE_IN (tint the colour in while the alpha rises),
// STATIC (hold), FADE_OUT (alpha falls back to zero), then it kills itself.
// The timing is copied literally: every phase lasts the given duration and
// counts down with Game.elapsed.
//
// ASSET SEAM: Java loads a banner PNG through BannerSprites. The PNG pipeline
// is not ported, so the port constructs the image from any Texture (a solid
// colour works, exactly like Chrome's procedural placeholders) or copies an
// existing Image, matching Java's two constructors.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Banner : public watabou::noosa::Image {
public:
	// Java: public Banner( Image sample )
	explicit Banner(const watabou::noosa::Image& sample);

	// Java: public Banner( Object tx )
	explicit Banner(const spd::Ref<watabou::noosa::Texture>& tx);

	// Java: public void show( int color, float fadeTime, float showTime )
	void show(int color, float fadeTime, float showTime);

	// Java: public void show( int color, float fadeTime )
	void show(int color, float fadeTime);

	void update() override;

private:
	// Java: private enum State { FADE_IN, STATIC, FADE_OUT }
	enum class State { FADE_IN, STATIC, FADE_OUT };

	State state_ = State::FADE_IN;

	float time_ = 0.0f;

	int color_ = 0;
	float fadeTime_ = 0.0f;
	float showTime_ = 0.0f;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
