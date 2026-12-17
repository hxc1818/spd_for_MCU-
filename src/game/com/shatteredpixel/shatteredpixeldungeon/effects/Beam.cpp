// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Beam.
// See Beam.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/watabou/noosa/Game.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Game;
using watabou::utils::PointF;

// Java: private Beam( PointF s, PointF e, Effects.Type asset, float duration )
// (:31-42)
Beam::Beam(const PointF& s, const PointF& e, Effects::Type asset,
           float duration)
    : watabou::noosa::Image(*Effects::get(asset)) {
	origin.set(0, height / 2);

	x = s.x - origin.x;
	y = s.y - origin.y;

	float dx = e.x - s.x;
	float dy = e.y - s.y;
	angle = static_cast<float>(std::atan2(static_cast<double>(dy),
	                                     static_cast<double>(dx)) * A);
	scale.x = static_cast<float>(std::sqrt(
	              static_cast<double>(dx * dx + dy * dy))) /
	          width;

	timeLeft = this->duration = duration;
}

// Java: @Override public void update() (:69-82)
void Beam::update() {
	Image::update();

	float p = timeLeft / duration;
	alpha(p);
	scale.set(scale.x, p);

	if ((timeLeft -= Game::elapsed) <= 0) {
		killAndErase();
	}
}

// Java: @Override public void draw() (:84-89)
void Beam::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Image::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public DeathRay(PointF s, PointF e) (:44-48)
Beam::DeathRay::DeathRay(const PointF& s, const PointF& e)
    : Beam(s, e, Effects::Type::DEATH_RAY, 0.5f) {}

// Java: public LightRay(PointF s, PointF e) (:50-54)
Beam::LightRay::LightRay(const PointF& s, const PointF& e)
    : Beam(s, e, Effects::Type::LIGHT_RAY, 1.0f) {}

// Java: public SunRay(PointF s, PointF e) (:56-61)
Beam::SunRay::SunRay(const PointF& s, const PointF& e)
    : Beam(s, e, Effects::Type::LIGHT_RAY, 1.0f) {
	tint(1, 1, 0.25f, 1);
}

// Java: public HealthRay(PointF s, PointF e) (:63-67)
Beam::HealthRay::HealthRay(const PointF& s, const PointF& e)
    : Beam(s, e, Effects::Type::HEALTH_RAY, 0.75f) {}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
