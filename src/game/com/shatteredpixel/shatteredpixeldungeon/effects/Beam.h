// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Beam
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Beam.java
//
// WHAT THIS IS: the stretched ray sprite used for death/light/health rays. The
// base class points an Image from start to end (angle + x scale from the
// distance) and shrinks it vertically while fading out.
//
// ASSET SEAM: Assets is not ported, so the effects sheet comes from
// Effects::setTexture (Effects.h). The private base constructor keeps Java's
// signature; the public nested rays have the same signatures as Java.
//
// BLENDING: Java's draw() switches to additive light mode around super.draw().
// The software Renderer has no blend modes (Renderer.h), so draw() is just
// Image::draw() and the light-mode switch is a documented no-op -- same
// decision as Emitter::draw.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Beam : public watabou::noosa::Image {
public:
	// Java: public static class DeathRay extends Beam (:44-48)
	class DeathRay;
	// Java: public static class LightRay extends Beam (:50-54)
	class LightRay;
	// Java: public static class SunRay extends Beam (:56-61)
	class SunRay;
	// Java: public static class HealthRay extends Beam (:63-67)
	class HealthRay;

	// Java: @Override public void update() (:69-82)
	void update() override;

	// Java: @Override public void draw() (:84-89)
	void draw() override;

private:
	// Java: private Beam( PointF s, PointF e, Effects.Type asset,
	//                     float duration ) (:31-42)
	Beam(const watabou::utils::PointF& s, const watabou::utils::PointF& e,
	     Effects::Type asset, float duration);

	// Java: private static final double A = 180 / Math.PI; (:27)
	static constexpr double A = 180.0 / 3.14159265358979323846;

	// Java: private float duration; private float timeLeft; (:29-31)
	float duration = 0;
	float timeLeft = 0;
};

class Beam::DeathRay : public Beam {
public:
	DeathRay(const watabou::utils::PointF& s, const watabou::utils::PointF& e);
};

class Beam::LightRay : public Beam {
public:
	LightRay(const watabou::utils::PointF& s, const watabou::utils::PointF& e);
};

class Beam::SunRay : public Beam {
public:
	SunRay(const watabou::utils::PointF& s, const watabou::utils::PointF& e);
};

class Beam::HealthRay : public Beam {
public:
	HealthRay(const watabou::utils::PointF& s, const watabou::utils::PointF& e);
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
