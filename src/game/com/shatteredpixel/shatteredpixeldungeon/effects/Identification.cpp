// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects
// .Identification. See Identification.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Identification.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Gizmo;
using watabou::noosa::particles::PixelParticle;
using watabou::utils::PointF;
using watabou::utils::Random;

// Java: public Identification( PointF p ) (:50-57)
Identification::Identification(PointF p) {
	for (size_t i = 0; i < sizeof(DOTS) / sizeof(DOTS[0]); i += 2) {
		add(spd::makeRef<Speck>(p.x, p.y, DOTS[i], DOTS[i + 1]));
		add(spd::makeRef<Speck>(p.x, p.y, DOTS[i], DOTS[i + 1]));
	}
}

// Java: @Override public void update() (:59-65)
void Identification::update() {
	Group::update();
	if (countLiving() == 0) {
		killAndErase();
	}
}

// Java: @Override public void draw() (:67-72)
void Identification::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Group::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public Speck( float x0, float y0, int mx, int my ) (:81-105)
Identification::Speck::Speck(float x0, float y0, int mx, int my) {
	color(COLOR);

	float x1 = x0 + mx * SIZE;
	float y1 = y0 + my * SIZE;

	PointF p = PointF().polar(Random::Float(2 * PointF::PI), 8);
	x0 += p.x;
	y0 += p.y;

	float dx = x1 - x0;
	float dy = y1 - y0;

	x = x0;
	y = y0;
	speed.set(dx, dy);
	acc.set(-dx / 4, -dy / 4);

	left = lifespan = 2.0f;
}

// Java: @Override public void update() (:107-116)
void Identification::Speck::update() {
	PixelParticle::update();

	am = 1 - std::fabs(left / lifespan - 0.5f) * 2;
	am *= am;
	size(am * SIZE);
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
