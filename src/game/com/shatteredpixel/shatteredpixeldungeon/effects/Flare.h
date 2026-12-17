// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Flare
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Flare.java
//
// WHAT THIS IS: a radial light burst. It builds a triangle fan (one centre
// vertex plus two vertices per ray) and a gradient texture, fades/scales over
// its duration, and rotates at angularSpeed.
//
// PORT NOTES
//   * The Java FloatBuffer/ShortBuffer geometry is kept as
//     std::vector<float> vertices and std::vector<uint16_t> indices; the fan
//     construction (centre UVs 0.25/0.75, ray angles) is copied literally.
//   * TextureCache.createGradient() is not ported: the same Nx1 gradient
//     texture is generated locally from the Java colour array
//     (createGradientTexture below).
//   * drawRays() submits the fan through Renderer::drawTriangles(), the port of
//     NoosaScript.drawElements(): the vertices are (x, y, u, v) and the
//     gradient texture + the Visual's lighting uniforms supply the colour,
//     exactly like the noosa shader (there is no per-vertex colour attribute).
//   * show() in Java is an instance method that adds `this` to the parent
//     group. The port's Group owns spd::Ref<Gizmo> (no GC) and `this` is not a
//     Ref, so Flare derives from std::enable_shared_from_this and show() hands
//     the parent shared_from_this(): construct Flares with spd::makeRef,
//     exactly as Java always constructs them with `new`. The return type stays
//     Java's Flare &.
//   * The Java `visual instanceof CharSprite` branch (destinationCenter) has
//     no RTTI counterpart; with no CharSprite in the port, show() always uses
//     visual.center(), which is the non-CharSprite branch.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Flare : public watabou::noosa::Visual,
              public std::enable_shared_from_this<Flare> {
public:
	// Java: public Flare( int nRays, float radius ) (:46-94)
	Flare(int nRays, float radius);

	// Java: public Flare color( int color, boolean lightMode ) (:96-102)
	// Keeps Visual's colour overloads visible (Java overloads, C++ hides).
	using watabou::noosa::Visual::color;
	Flare& color(int color, bool lightMode);

	// Java: public Flare show( Visual visual, float duration ) (:104-115)
	Flare& show(watabou::noosa::Group& parent,
	            watabou::noosa::Visual& visual, float duration);

	// Java: public Flare show( Group parent, PointF pos, float duration )
	// (:117-125)
	Flare& show(watabou::noosa::Group& parent,
	            watabou::utils::PointF pos, float duration);

	// Java: @Override public void update() (:127-146)
	void update() override;

	// Java: @Override public void draw() (:148-164)
	void draw() override;

private:
	// Java: private void drawRays() (:166-181) -- binds the gradient texture
	// and submits the fan (nRays triangles) through the Renderer.
	void drawRays();

	// Java: private float duration = 0; private float lifespan; (:29-30)
	float duration = 0;
	float lifespan = 0;

	// Java: private boolean lightMode = true; (:32)
	bool lightMode = true;

	// Java: private SmartTexture texture; (:34)
	spd::Ref<watabou::noosa::Texture> texture;

	// Java: private FloatBuffer vertices; private ShortBuffer indices; (:36-37)
	std::vector<float> vertices;
	std::vector<uint16_t> indices;

	// Java: private int nRays; (:39)
	int nRays = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
