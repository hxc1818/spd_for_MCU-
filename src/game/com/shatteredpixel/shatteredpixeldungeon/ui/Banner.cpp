// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Banner.
// See Banner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Banner.h"

#include <limits>

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public Banner( Image sample )
Banner::Banner(const watabou::noosa::Image& sample) : watabou::noosa::Image() {
	copy(sample);
	alpha(0.0f);
}

// Java: public Banner( Object tx )
Banner::Banner(const spd::Ref<watabou::noosa::Texture>& tx)
    : watabou::noosa::Image(tx) {
	alpha(0.0f);
}

// Java: public void show( int color, float fadeTime, float showTime )
void Banner::show(int color, float fadeTime, float showTime) {
	color_ = color;
	fadeTime_ = fadeTime;
	showTime_ = showTime;

	state_ = State::FADE_IN;

	time_ = fadeTime;
}

// Java: public void show( int color, float fadeTime )
void Banner::show(int color, float fadeTime) {
	show(color, fadeTime, std::numeric_limits<float>::max());
}

// Java: public void update()
void Banner::update() {
	watabou::noosa::Image::update();

	time_ -= watabou::noosa::Game::elapsed;
	if (time_ >= 0.0f) {
		const float p = time_ / fadeTime_;

		switch (state_) {
		case State::FADE_IN:
			tint(color_, p);
			alpha(1.0f - p);
			break;
		case State::STATIC:
			resetColor();
			break;
		case State::FADE_OUT:
			resetColor();
			alpha(p);
			break;
		}
	} else {
		switch (state_) {
		case State::FADE_IN:
			time_ = showTime_;
			state_ = State::STATIC;
			break;
		case State::STATIC:
			time_ = fadeTime_;
			state_ = State::FADE_OUT;
			break;
		case State::FADE_OUT:
			killAndErase();
			break;
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
