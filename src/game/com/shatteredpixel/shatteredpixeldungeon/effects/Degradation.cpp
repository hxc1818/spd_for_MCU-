// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Degradation.
// See Degradation.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Degradation.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::particles::PixelParticle;
using watabou::utils::PointF;
using watabou::utils::Random;

// Java: public static Degradation weapon( PointF p ) (:67-69)
spd::Ref<Degradation> Degradation::weapon(PointF p) {
	// Java's factory calls the private constructor from inside the class; the
	// C++ `new` expression keeps that access (std::make_shared would not).
	return spd::Ref<Degradation>(new Degradation(
	    p, WEAPON, static_cast<int>(sizeof(WEAPON) / sizeof(WEAPON[0]))));
}

// Java: public static Degradation armor( PointF p ) (:71-73)
spd::Ref<Degradation> Degradation::armor(PointF p) {
	return spd::Ref<Degradation>(new Degradation(
	    p, ARMOR, static_cast<int>(sizeof(ARMOR) / sizeof(ARMOR[0]))));
}

// Java: public static Degradation ring( PointF p ) (:75-77)
spd::Ref<Degradation> Degradation::ring(PointF p) {
	return spd::Ref<Degradation>(new Degradation(
	    p, RING, static_cast<int>(sizeof(RING) / sizeof(RING[0]))));
}

// Java: public static Degradation wand( PointF p ) (:79-81)
spd::Ref<Degradation> Degradation::wand(PointF p) {
	return spd::Ref<Degradation>(new Degradation(
	    p, WAND, static_cast<int>(sizeof(WAND) / sizeof(WAND[0]))));
}

// Java: private Degradation( PointF p, int[] matrix ) (:83-89)
Degradation::Degradation(PointF p, const int* matrix, int length) {
	for (int i = 0; i < length; i += 2) {
		add(spd::makeRef<Speck>(p.x, p.y, matrix[i], matrix[i + 1]));
		add(spd::makeRef<Speck>(p.x, p.y, matrix[i], matrix[i + 1]));
	}
}

// Java: @Override public void update() (:91-97)
void Degradation::update() {
	Group::update();
	if (countLiving() == 0) {
		killAndErase();
	}
}

// Java: @Override public void draw() (:99-104)
void Degradation::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Group::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public Speck( float x0, float y0, int mx, int my ) (:113-137)
Degradation::Speck::Speck(float x0, float y0, int mx, int my) {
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

// Java: @Override public void update() (:139-146)
void Degradation::Speck::update() {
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
