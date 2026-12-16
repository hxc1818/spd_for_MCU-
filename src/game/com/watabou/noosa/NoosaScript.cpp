// SPD C++17 port -- com.watabou.noosa.NoosaScript. See NoosaScript.h.
#include "game/com/watabou/noosa/NoosaScript.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

NoosaScript& NoosaScript::get() {
	static NoosaScript instance;
	return instance;
}

void NoosaScript::brightness(float brightnessValue) {
	brightnessMulti = brightnessValue;
}

Lighting NoosaScript::lighting(float rm, float gm, float bm, float am,
                               float ra, float ga, float ba, float aa) {
	// Java:
	//   rm *= brightnessMulti; gm *= brightnessMulti; bm *= brightnessMulti;
	//   uColorM.value4f( rm, gm, bm, am );
	//   uColorA.value4f( ra, ga, ba, aa );
	Lighting result;
	result.rm = rm * brightnessMulti;
	result.gm = gm * brightnessMulti;
	result.bm = bm * brightnessMulti;
	result.am = am;
	result.ra = ra;
	result.ga = ga;
	result.ba = ba;
	result.aa = aa;
	return result;
}

void NoosaScript::resetCamera() {
	// Java: lastCamera = null;
	lastCamera_ = nullptr;
}

void NoosaScript::camera(Camera* cameraValue) {
	// Java: if (camera == null) camera = Camera.main;
	if (cameraValue == nullptr) cameraValue = Camera::main.get();
	if (cameraValue == nullptr) return;

	// Java: if (camera != lastCamera && camera.matrix != null) { ... }
	if (cameraValue == lastCamera_) return;
	lastCamera_ = cameraValue;

	Renderer* renderer = Game::renderer();
	if (renderer == nullptr) return;

	// Java: if (!camera.fullScreen) glScissor(...) else glDisable(GL_SCISSOR).
	if (!cameraValue->fullScreen) {
		renderer->setClip(utils::Rect(
		    cameraValue->x,
		    Game::height - cameraValue->screenHeight - cameraValue->y,
		    cameraValue->x + cameraValue->screenWidth,
		    Game::height - cameraValue->y));
	} else {
		renderer->resetClip();
	}
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
