// SPD C++17 port -- com.watabou.noosa.NoosaScript (SPN v4.0.3)
//
// Faithful port of the NON-GLSL API surface of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/NoosaScript.java
//
// WHAT HAS NO C++ COUNTERPART (documented, not invented)
//   * The GLSL program itself (uCamera/uModel/uTex/uColorM/uColorA uniforms,
//     aXYZW/aUV attributes and the vertex/fragment shader source). The C++
//     renderer deliberately abstracts shaders away: Renderer::drawTexture()
//     takes a Transform2D + Camera for uCamera/uModel, a Texture for uTex, and
//     a Lighting value for uColorM/uColorA. There is no second shader system.
//   * drawElements / drawQuad(FloatBuffer) / drawQuad(Vertexbuffer) /
//     drawQuadSet(...): quad submission is Renderer's job in this port.
//   * The `use()`/`unuse()` program binding: nothing binds programs.
//
// WHAT IS KEPT
//   * the static brightness multiplier and brightness(float), which Java
//     applies to the red/green/blue colour-multiplier uniforms.
//   * lighting(...), which returns the SAME Lighting struct the software
//     renderer consumes (with the brightness multiplier applied exactly like
//     Java's lighting()).
//   * camera(Camera) / resetCamera(): Java updates uCamera and the GL scissor
//     rectangle. The C++ equivalent of the scissor is Renderer::setClip() /
//     resetClip(); uCamera is used directly by drawTexture(), so only the
//     scissor side is applied here.
//   * get(), the singleton accessor standing in for Script.use(...).

#pragma once

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Visual.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class NoosaScript {
public:
	// Java: public static NoosaScript get()
	static NoosaScript& get();

	// Java: public static void brightness( float brightness )
	static void brightness(float brightnessValue);

	// Java: public static float brightnessMulti = 1f;
	inline static float brightnessMulti = 1.0f;

	// Java: public void lighting( float rm, float gm, float bm, float am,
	//                             float ra, float ga, float ba, float aa )
	// Applies brightnessMulti to rm/gm/bm and returns the uniform values in the
	// form the software rasteriser already understands.
	Lighting lighting(float rm, float gm, float bm, float am,
	                  float ra, float ga, float ba, float aa);

	// Java: public void resetCamera()
	void resetCamera();

	// Java: public void camera( Camera camera )
	void camera(Camera* cameraValue);

private:
	NoosaScript() = default;

	// Java: private Camera lastCamera;
	Camera* lastCamera_ = nullptr;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
