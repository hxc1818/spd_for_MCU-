// SPD C++17 port -- com.watabou.noosa.Camera (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Camera.java
//
// A Camera is a Gizmo that maps world coordinates to screen pixels:
//
//   screen = (world - (scroll + shake)) * zoom + (x, y)
//
// The Java class stores a 4x4 GL matrix; the port keeps the same matrix[] for
// parity but the software renderer uses worldToScreen()/screenToCamera(),
// which are the same transform written out (Camera.java:280-315).
//
// Static state (`main`, `all`) mirrors the Java statics. Refs are used because
// Camera.reset() replaces the whole list while old cameras may still be
// referenced by a Visual.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Visual;

class Camera : public Gizmo {
public:
	// Java: public static Camera main;
	inline static spd::Ref<Camera> main;

	Camera(int x, int y, int width, int height, float zoom);

	bool fullScreen = false;
	float zoom = 1;

	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;

	// Java: int screenWidth, screenHeight; (package-private)
	int screenWidth = 0;
	int screenHeight = 0;

	// Java: public float[] matrix = new float[16];
	float matrix[16] = {};

	utils::PointF edgeScroll{0, 0};
	utils::PointF scroll{0, 0};
	utils::PointF centerOffset{0, 0};

	static spd::Ref<Camera> reset();
	static spd::Ref<Camera> reset(const spd::Ref<Camera>& newCamera);
	static spd::Ref<Camera> add(const spd::Ref<Camera>& camera);
	static spd::Ref<Camera> remove(const spd::Ref<Camera>& camera);
	static void updateAll();
	static spd::Ref<Camera> createFullscreen(float zoom);

	void destroy() override;
	void update() override;

	void zoomTo(float value);
	void zoomTo(float value, float fx, float fy);
	void resize(int width, int height);

	utils::PointF center() const;  // Java: public PointF center()

	bool hitTest(float x, float y) const;

	void shift(const utils::PointF& point);

	void setCenterOffset(float x, float y);

	void snapTo(float x, float y);
	void snapTo(const utils::PointF& point);

	void panTo(const utils::PointF& dst, float intensity);
	void panFollow(const spd::Ref<Visual>& target, float intensity);
	Visual* followTarget() const;
	void setFollowDeadzone(float deadzone);

	utils::PointF screenToCamera(int px, int py) const;
	utils::Point cameraToScreen(float wx, float wy) const;

	float screenWidthF() const;   // Java: screenWidth()
	float screenHeightF() const;  // Java: screenHeight()

	// Port-only: the full world->screen transform including shake, used by
	// the software rasteriser. Java applies this through matrix[] in GL.
	utils::PointF worldToScreen(float wx, float wy) const;

	// Port-only: the camera's affine transform (zoom + offset + shake) used by
	// Renderer to compose with a Visual's model matrix.
	Transform2D renderTransform() const;

	float shakeX() const { return shakeX_; }
	float shakeY() const { return shakeY_; }

	void shake(float magnitude, float duration);

protected:
	void updateMatrix();

private:
	static std::vector<spd::Ref<Camera>>& all();

	inline static float invW2 = 0;
	inline static float invH2 = 0;

	float shakeMagX_ = 10.0f;
	float shakeMagY_ = 10.0f;
	float shakeTime_ = 0.0f;
	float shakeDuration_ = 1.0f;

	// Java: protected float shakeX, shakeY;
	float shakeX_ = 0;
	float shakeY_ = 0;

	spd::Ref<Visual> followTarget_;
	utils::PointF panTarget_{0, 0};
	// Camera pans to its target in 1/intensity seconds (speed decays).
	float panIntensity_ = 0.0f;
	// Percentage of the screen ignored when follow-panning.
	float followDeadzone_ = 0.0f;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
