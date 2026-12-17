// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.CircleArc
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   CircleArc.java
//
// WHAT THIS IS: a configurable circular arc made of a triangle fan. `sweep`
// (0..1) selects how much of the circle is covered; the arc shrinks as it
// ages and the triangle buffer is regenerated whenever it is dirty.
//
// PORT NOTES
//   * The Java FloatBuffer/ShortBuffer geometry is kept as
//     std::vector<float> vertices and std::vector<uint16_t> indices; the
//     triangle construction (including the start angle formula) is copied
//     literally.
//   * TextureCache.createSolid( 0xFFFFFFFF ) is Texture::solid, the ported
//     equivalent (Texture.h).
//   * draw() submits the fan through Renderer::drawTriangles(), the port of
//     NoosaScript.drawElements(): the vertices are (x, y, u, v) and the solid
//     texture + the Visual's lighting uniforms supply the colour, exactly
//     like the noosa shader (there is no per-vertex colour attribute). The
//     lightMode blend switch is applied and restored like Java.
//   * show() adds `this` to a parent group in Java; the port derives from
//     std::enable_shared_from_this and hands the parent shared_from_this()
//     (construct CircleArcs with spd::makeRef), keeping Java's signatures.
#pragma once

#include <array>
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

class CircleArc : public watabou::noosa::Visual,
                  public std::enable_shared_from_this<CircleArc> {
public:
	// Java: public CircleArc( int triangles, float radius ) (:46-75)
	CircleArc(int triangles, float radius);

	// Java: public CircleArc color( int color, boolean lightMode ) (:77-83)
	using watabou::noosa::Visual::color;
	CircleArc& color(int color, bool lightMode);

	// Java: public CircleArc show( Visual visual, float duration ) (:85-92)
	CircleArc& show(watabou::noosa::Group& parent,
	                watabou::noosa::Visual& visual, float duration);

	// Java: public CircleArc show(Group parent, PointF pos, float duration)
	// (:94-101)
	CircleArc& show(watabou::noosa::Group& parent,
	                watabou::utils::PointF pos, float duration);

	// Java: public void setSweep( float sweep ) (:103-108)
	void setSweep(float sweep);

	// Java: public float getSweep() (:110-112)
	float getSweep();

	// Java: @Override public void update() (:146-160)
	void update() override;

	// Java: @Override public void draw() (:162-186)
	void draw() override;

private:
	// Java: private void updateTriangles() (:114-144)
	void updateTriangles();

	// Java: private float duration = 0; private float lifespan; (:29-30)
	float duration = 0;
	float lifespan = 0;

	// 1f is an entire 360 degree sweep
	// Java: private float sweep; private boolean dirty; (:32-34)
	float sweep = 1.0f;
	bool dirty = false;

	// Java: private boolean lightMode = true; (:36)
	bool lightMode = true;

	// Java: private SmartTexture texture; (:38)
	spd::Ref<watabou::noosa::Texture> texture;

	// Java: protected float[] vertices; (:40)
	std::array<float, 4> vertices{};
	// Java: private FloatBuffer verticesBuffer; private ShortBuffer indices;
	// (:41-42)
	std::vector<float> verticesBuffer;
	std::vector<uint16_t> indices;

	// Java: private int nTris; private float rad; (:44-45)
	int nTris = 0;
	float rad = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
