// Tests for the SPD ui Banner port.
//
// WHAT THIS PINS
//  1. Both Java constructors start invisible (alpha 0); the Image-sample form
//     copies the sample's texture, size and scale.
//  2. The FADE_IN phase tints the requested colour in while the alpha rises
//     (p = remaining / fadeTime), then STATIC holds for showTime, then
//     FADE_OUT lowers the alpha back to 0 and the banner kills itself.
//  3. show(color, fadeTime) uses an effectively infinite hold time.
//  4. update() still runs the Visual motion integration (super.update()).
//  5. killAndErase() detaches the banner from its parent group.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Banner.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Banner;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// One frame of Game time.
void step(Banner& banner, float dt) {
	Game::elapsed = dt;
	banner.update();
}

}  // namespace

int main() {
	auto texture = Texture::solid(0xFFFF0000u);

	// ------------------------------------------------ 1: construction
	{
		Banner banner(texture);
		checkNear(banner.alpha(), 0.0f, "a fresh banner is invisible");
		check(banner.texture == texture, "the texture constructor keeps the texture");
	}

	{
		Image sample(texture);
		sample.scale.set(8.0f, 4.0f);
		sample.hardlight(0xFF0000);

		Banner banner(sample);
		checkNear(banner.alpha(), 0.0f, "the sample banner starts invisible");
		check(banner.texture == sample.texture, "copy() keeps the texture");
		checkNear(banner.scale.x, 8.0f, "copy() keeps the scale x");
		checkNear(banner.scale.y, 4.0f, "copy() keeps the scale y");
		checkNear(banner.widthScaled(), 8.0f, "the copied banner is 8 px wide");
		checkNear(banner.rm, sample.rm, "copy() keeps the tint");
	}

	// ------------------------------------------------ 2: the three phases
	{
		auto banner = spd::makeRef<Banner>(texture);
		Group holder;
		holder.add(banner);

		banner->show(0xFF00FF00, 1.0f, 2.0f);

		step(*banner, 0.25f);  // time 0.75, p 0.75
		checkNear(banner->alpha(), 0.25f, "fade-in alpha is 1 - p");
		checkNear(banner->rm, 0.25f, "fade-in tint strength is p");
		checkNear(banner->ga, 0.75f, "the green tint channel is p");
		checkNear(banner->ra, 0.0f, "the red tint channel stays 0");

		step(*banner, 0.25f);
		step(*banner, 0.25f);
		step(*banner, 0.25f);  // time hits 0 exactly: still fade-in, p 0
		checkNear(banner->alpha(), 1.0f, "fade-in ends fully visible");
		checkNear(banner->rm, 1.0f, "fade-in ends untinted");

		step(*banner, 0.25f);  // time < 0: FADE_IN -> STATIC
		check(banner->exists, "the banner survives the fade-in");
		checkNear(banner->alpha(), 1.0f, "STATIC keeps the alpha");
		checkNear(banner->rm, 1.0f, "STATIC resets the tint");

		for (int i = 0; i < 7; ++i) step(*banner, 0.25f);  // 2.0 -> 0.25
		check(banner->exists, "STATIC holds the banner for showTime");
		step(*banner, 0.25f);  // 0.0 still STATIC
		step(*banner, 0.25f);  // time < 0: STATIC -> FADE_OUT
		check(banner->exists, "the banner is still alive when fading out");

		step(*banner, 0.25f);  // time 0.75, p 0.75
		checkNear(banner->alpha(), 0.75f, "fade-out alpha is p");
		checkNear(banner->rm, 1.0f, "fade-out resets the tint");

		step(*banner, 0.25f);
		step(*banner, 0.25f);
		step(*banner, 0.25f);  // time 0: alpha 0
		checkNear(banner->alpha(), 0.0f, "fade-out ends transparent");

		step(*banner, 0.25f);  // time < 0: kill
		check(!banner->exists, "the banner kills itself after fading out");
		check(!banner->alive, "the killed banner is not alive");
		check(holder.indexOf(banner.get()) == -1,
		      "the killed banner is erased from its parent");
		check(banner->parent == nullptr, "the killed banner is detached");
	}

	// ------------------------------------------- 3: the endless overload
	{
		Banner banner(texture);
		banner.show(0xFFFF0000, 0.5f);

		step(banner, 0.25f);  // fade-in p 0.5
		checkNear(banner.alpha(), 0.5f, "endless banner fades in");
		step(banner, 0.25f);  // time 0, p 0
		checkNear(banner.alpha(), 1.0f, "endless banner finishes fading in");
		step(banner, 0.25f);  // FADE_IN -> STATIC with Float.MAX_VALUE
		check(banner.exists, "the endless banner is not killed");

		for (int i = 0; i < 20; ++i) step(banner, 1.0f);
		check(banner.exists, "the endless banner holds forever");
		checkNear(banner.alpha(), 1.0f, "the endless banner stays visible");
	}

	// ------------------------------------------- 4: Visual motion still runs
	{
		Banner banner(texture);
		banner.show(0xFFFFFFFF, 1.0f, 1.0f);
		banner.x = 0.0f;
		banner.speed.x = 10.0f;
		step(banner, 0.5f);
		checkNear(banner.x, 5.0f, "update() integrates the Visual motion");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("banner: all %d checks passed\n", g_checks);
	return 0;
}
