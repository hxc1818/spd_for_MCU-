// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Flare.
// See Flare.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"

#include <array>
#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Bitmap;
using watabou::noosa::Game;
using watabou::noosa::Group;
using watabou::noosa::Texture;
using watabou::noosa::Visual;
using watabou::utils::PointF;

namespace {

// Java: TextureCache.createGradient( gradient ) -- a 1xN texture whose rows
// are the given ARGB colours. The port builds the same pixels directly (the
// texture cache is not part of the software renderer).
spd::Ref<Texture> createGradientTexture(const uint32_t* gradient, int count) {
	auto bitmap = spd::makeRef<Bitmap>(1, count);
	for (int i = 0; i < count; i++) {
		// Java packs 0xAARRGGBB and Pixmap wants RGBA8888; Bitmap stores
		// 0xAARRGGBB (Bitmap.h), so the Java literal goes in unchanged.
		bitmap->set(0, i, gradient[i]);
	}
	return spd::makeRef<Texture>(bitmap);
}

}  // namespace

// Java: public Flare( int nRays, float radius ) (:46-94)
// `nRays` -> rayCount: the parameter would shadow the member of the same name.
Flare::Flare(int rayCount, float radius) : Visual(0, 0, 0, 0) {
	const uint32_t gradient[] = {0xFFFFFFFFu, 0xBBFFFFFFu, 0x88FFFFFFu,
	                             0x00FFFFu, 0x00FFFFFFu};
	texture = createGradientTexture(gradient, 5);

	nRays = rayCount;

	angle = 45;
	angularSpeed = 180;

	// Java: ByteBuffer.allocateDirect( (nRays * 2 + 1) * 4 * Float.SIZE / 8 )
	//       .asFloatBuffer() -- one vec2 per vertex (position + u,v pair), so
	//       the vector below holds x, y, u, v per vertex exactly like Java.
	std::array<float, 4> v{};

	v[0] = 0;
	v[1] = 0;
	v[2] = 0.25f;
	v[3] = 0;
	vertices.insert(vertices.end(), v.begin(), v.end());

	v[2] = 0.75f;
	v[3] = 0;

	for (int i = 0; i < nRays; i++) {
		float a = static_cast<float>(i) * 3.1415926f * 2 /
		          static_cast<float>(nRays);
		v[0] = static_cast<float>(std::cos(static_cast<double>(a))) * radius;
		v[1] = static_cast<float>(std::sin(static_cast<double>(a))) * radius;
		vertices.insert(vertices.end(), v.begin(), v.end());

		a += 3.1415926f * 2 / static_cast<float>(nRays) / 2;
		v[0] = static_cast<float>(std::cos(static_cast<double>(a))) * radius;
		v[1] = static_cast<float>(std::sin(static_cast<double>(a))) * radius;
		vertices.insert(vertices.end(), v.begin(), v.end());

		indices.push_back(0);
		indices.push_back(static_cast<uint16_t>(1 + i * 2));
		indices.push_back(static_cast<uint16_t>(2 + i * 2));
	}
}

// Java: public Flare color( int color, boolean lightMode ) (:96-102)
Flare& Flare::color(int colorValue, bool lightMode) {
	this->lightMode = lightMode;
	hardlight(colorValue);

	return *this;
}

// Java: public Flare show( Visual visual, float duration ) (:104-115)
Flare& Flare::show(Group& parent, Visual& visual, float duration) {
	PointF center = visual.center();
	point(center);
	parent.addToBack(shared_from_this());

	lifespan = this->duration = duration;
	if (lifespan > 0) scale.set(0);

	return *this;
}

// Java: public Flare show( Group parent, PointF pos, float duration )
// (:117-125)
Flare& Flare::show(Group& parent, PointF pos, float duration) {
	point(pos);
	parent.add(shared_from_this());

	lifespan = this->duration = duration;
	if (lifespan > 0) scale.set(0);

	return *this;
}

// Java: @Override public void update() (:127-146)
void Flare::update() {
	Visual::update();

	if (duration > 0) {
		if ((lifespan -= Game::elapsed) > 0) {
			float p = 1 - lifespan / duration;  // 0 -> 1
			p = p < 0.25f ? p * 4 : (1 - p) * 1.333f;
			scale.set(p);
			alpha(p);
		} else {
			killAndErase();
		}
	}
}

// Java: @Override public void draw() (:148-164)
void Flare::draw() {
	Visual::draw();

	if (lightMode) {
		// Java: Blending.setLightMode(); drawRays(); setNormalMode();
		watabou::noosa::Renderer* renderer = Game::renderer();
		if (renderer != nullptr) renderer->setLightMode();
		drawRays();
		if (renderer != nullptr) renderer->setNormalMode();
	} else {
		drawRays();
	}
}

// Java: private void drawRays() (:166-181)
void Flare::drawRays() {
	// Java binds the gradient texture and submits the triangle fan through
	// NoosaScript.drawElements( vertices, indices, nRays * 3 ).
	// SEAM: the software Renderer only rasterises textured quads
	// (Renderer::drawTexture) -- there is no triangle primitive, so the fan is
	// not drawn. The vertex/index data above is the ported part.
	(void)nRays;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
