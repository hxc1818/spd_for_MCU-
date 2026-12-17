// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.CircleArc.
// See CircleArc.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CircleArc.h"

#include "game/com/watabou/noosa/Game.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Game;
using watabou::noosa::Group;
using watabou::noosa::Texture;
using watabou::noosa::Visual;
using watabou::utils::PointF;

// Java: public CircleArc( int triangles, float radius ) (:46-75)
CircleArc::CircleArc(int triangles, float radius) : Visual(0, 0, 0, 0) {
	texture = Texture::solid(0xFFFFFFFF);

	nTris = triangles;
	rad = radius;

	verticesBuffer.reserve(static_cast<size_t>(nTris * 2 + 1) * 4);
	indices.reserve(static_cast<size_t>(nTris) * 3);

	sweep = 1.0f;
	updateTriangles();
}

// Java: public CircleArc color( int color, boolean lightMode ) (:77-83)
CircleArc& CircleArc::color(int colorValue, bool lightMode) {
	this->lightMode = lightMode;
	hardlight(colorValue);

	return *this;
}

// Java: public CircleArc show( Visual visual, float duration ) (:85-92)
CircleArc& CircleArc::show(Group& parent, Visual& visual, float duration) {
	PointF center = visual.center();
	point(center);
	parent.addToBack(shared_from_this());

	lifespan = this->duration = duration;

	return *this;
}

// Java: public CircleArc show(Group parent, PointF pos, float duration)
// (:94-101)
CircleArc& CircleArc::show(Group& parent, PointF pos, float duration) {
	point(pos);
	parent.add(shared_from_this());

	lifespan = this->duration = duration;

	return *this;
}

// Java: public void setSweep( float sweep ) (:103-108)
void CircleArc::setSweep(float sweep) {
	if (sweep != this->sweep) {
		this->sweep = sweep;
		dirty = true;
	}
}

// Java: public float getSweep() (:110-112)
float CircleArc::getSweep() {
	return sweep;
}

// Java: private void updateTriangles() (:114-144)
void CircleArc::updateTriangles() {
	dirty = false;

	verticesBuffer.clear();
	indices.clear();

	vertices[0] = 0;
	vertices[1] = 0;
	vertices[2] = 0.25f;
	vertices[3] = 0;
	verticesBuffer.insert(verticesBuffer.end(), vertices.begin(),
	                      vertices.end());

	vertices[2] = 0.75f;
	vertices[3] = 0;

	// starting position is very top by default, use angle to adjust this.
	double start = 2 * (3.14159265358979323846 -
	                    3.14159265358979323846 * static_cast<double>(sweep)) -
	               3.14159265358979323846 / 2.0;

	for (int i = 0; i < nTris; i++) {
		double a = start +
		           static_cast<double>(i) * 3.14159265358979323846 * 2 /
		               static_cast<double>(nTris) *
		               static_cast<double>(sweep);
		vertices[0] = static_cast<float>(std::cos(a)) * rad;
		vertices[1] = static_cast<float>(std::sin(a)) * rad;
		verticesBuffer.insert(verticesBuffer.end(), vertices.begin(),
		                      vertices.end());

		// Java: a += 3.1415926f * 2 / nTris * sweep; -- float literal and
		// float sweep, but `a` is a double so the addition widens.
		a += static_cast<double>(3.1415926f * 2 /
		                         static_cast<float>(nTris) * sweep);
		vertices[0] = static_cast<float>(std::cos(a)) * rad;
		vertices[1] = static_cast<float>(std::sin(a)) * rad;
		verticesBuffer.insert(verticesBuffer.end(), vertices.begin(),
		                      vertices.end());

		indices.push_back(0);
		indices.push_back(static_cast<uint16_t>(1 + i * 2));
		indices.push_back(static_cast<uint16_t>(2 + i * 2));
	}
}

// Java: @Override public void update() (:146-160)
void CircleArc::update() {
	Visual::update();

	if (duration > 0) {
		if ((lifespan -= Game::elapsed) > 0) {
			sweep = lifespan / duration;
			dirty = true;
		} else {
			killAndErase();
		}
	}
}

// Java: @Override public void draw() (:162-186)
void CircleArc::draw() {
	Visual::draw();

	if (dirty) {
		updateTriangles();
	}

	// Java (lightMode) Blending.setLightMode() is expressible now
	// (Renderer::BlendMode), but there is nothing to draw in that mode yet:
	// the fan needs a triangle primitive.

	// Java submits the triangle fan through NoosaScript.drawElements( ... ).
	// SEAM: the software Renderer has no triangle primitive (see CircleArc.h).
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
