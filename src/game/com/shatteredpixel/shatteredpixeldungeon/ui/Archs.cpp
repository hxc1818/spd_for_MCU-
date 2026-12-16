// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Archs.
// See Archs.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Archs.h"

#include <cmath>
#include <initializer_list>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.ARCS_BG / ARCS_FG ). Without the
// HAL asset loader each tiling texture is a deterministic placeholder: a dark
// base with a lighter vertical stripe every 16 px, which makes the scroll
// visible.
const spd::Ref<Texture>& archesTexture(bool foreground) {
	static spd::Ref<Texture> bg =
	    Texture::get(Assets::Interfaces::ARCS_BG);
	static spd::Ref<Texture> fg =
	    Texture::get(Assets::Interfaces::ARCS_FG);
	static spd::Ref<Texture> bgFallback;
	static spd::Ref<Texture> fgFallback;

	spd::Ref<Texture>& cache = foreground ? fg : bg;
	if (cache != nullptr) return cache;

	spd::Ref<Texture>& fallback = foreground ? fgFallback : bgFallback;
	if (fallback == nullptr) {
		const uint32_t base = foreground ? 0xFF202020u : 0xFF101010u;
		const uint32_t stripe = foreground ? 0xFF404040u : 0xFF282828u;
		auto bitmap = spd::makeRef<Bitmap>(64, 64, base);
		for (int x = 0; x < 64; x += 16) {
			bitmap->fillRect(x, 0, 2, 64, stripe);
		}
		fallback = spd::makeRef<Texture>(bitmap);
	}
	return fallback;
}

// Java: TextureCache.createGradient( colors... ). No gradient cache exists in
// the port: a 1 x N texture holds the exact ARGB stops (TitleBackground does
// the same). The renderer samples nearest, so the ramp is banded.
spd::Ref<Image> gradientImage(std::initializer_list<uint32_t> colors) {
	const int n = static_cast<int>(colors.size());
	auto bitmap = spd::makeRef<Bitmap>(1, n);
	int row = 0;
	for (const uint32_t color : colors) {
		bitmap->set(0, row++, color);
	}
	return spd::makeRef<Image>(spd::makeRef<Texture>(bitmap));
}

}  // namespace

// Java: private static float offsB = 0; private static float offsF = 0;
float Archs::offsB = 0.0f;
float Archs::offsF = 0.0f;

Archs::Archs() {
	// Java's super() ran createChildren(); init() is the C++ stand-in.
	init();
}

// Java: @Override protected void createChildren() (:44-59)
void Archs::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (archsInitialized_) return;
	archsInitialized_ = true;

	arcsBg = spd::makeRef<watabou::noosa::SkinnedBlock>(
	    1.0f, 1.0f, archesTexture(false));
	arcsBg->autoAdjust = true;
	arcsBg->offsetTo(0.0f, offsB);
	add(arcsBg);

	arcsFg = spd::makeRef<watabou::noosa::SkinnedBlock>(
	    1.0f, 1.0f, archesTexture(true));
	arcsFg->autoAdjust = true;
	arcsFg->offsetTo(0.0f, offsF);
	add(arcsFg);

	// Java: darkness = new Image(TextureCache.createGradient(...)); angle = 90.
	darkness = gradientImage(
	    {0x00000000u, 0x22000000u, 0x55000000u, 0x99000000u, 0xEE000000u});
	darkness->angle = 90.0f;
	add(darkness);
}

// Java: @Override protected void layout() (:61-72)
void Archs::layout() {
	watabou::noosa::ui::Component::layout();

	if (arcsBg) {
		arcsBg->size(width_, height_);
		const int tw = arcsBg->texture ? arcsBg->texture->width() : 0;
		if (tw > 0) {
			// Java: texture.width / 4 is int division, the rest is float
			// (`width % texture.width` is float remainder -> fmod).
			arcsBg->offset(static_cast<float>(tw / 4) -
			                   std::fmod(width_, static_cast<float>(tw)) / 2.0f,
			               0.0f);
		}
	}

	if (arcsFg) {
		arcsFg->size(width_, height_);
		const int tw = arcsFg->texture ? arcsFg->texture->width() : 0;
		if (tw > 0) {
			arcsFg->offset(static_cast<float>(tw / 4) -
			                   std::fmod(width_, static_cast<float>(tw)) / 2.0f,
			               0.0f);
		}
	}

	if (darkness) {
		darkness->x = width_;
		darkness->scale.x = height_ / 5.0f;
		darkness->scale.y = width_;
	}
}

// Java: @Override public void update() (:74-89)
void Archs::update() {
	watabou::noosa::ui::Component::update();

	float shift = watabou::noosa::Game::elapsed * SCROLL_SPEED;
	if (reversed) {
		shift = -shift;
	}

	if (arcsBg) {
		arcsBg->offset(0.0f, shift);
		offsB = arcsBg->offsetY();
	}
	if (arcsFg) {
		arcsFg->offset(0.0f, shift * 2.0f);
		offsF = arcsFg->offsetY();
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
