// SPD C++17 port -- software renderer: the bridge between noosa and the HAL.
//
// noosa draws GL quads through NoosaScript. The PC port has no GL: the HAL
// (src/hal/hal.h) hands us a 480x320 RGB565 framebuffer contract with banded
// commits. Renderer owns that framebuffer, composites textured quads into it
// in software (nearest-neighbour sampling, noosa's lighting equation, and the
// two blend functions the game actually requests), and presents it through
// hal_display_commit_band() + hal_display_present().
//
// Deliberate limitations, documented rather than hidden:
//  * nearest-neighbour filtering (SPD is pixel art and uses NEAREST anyway);
//  * only the two blend functions com.watabou.glwrap.Blending exposes
//    (Normal and Light, see BlendMode) -- SPD never disables GL blending;
//  * no shader programs -- the only lighting path is Visual's eight floats.
//
// The rasteriser is deterministic: integer destination walks, float source
// mapping with no fast-math (the build forbids it).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Rect.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Renderer {
public:
	// Java: com.watabou.glwrap.Blending -- the blend functions the game
	// requests. Normal is GL_SRC_ALPHA/GL_ONE_MINUS_SRC_ALPHA (source-over);
	// Light is GL_SRC_ALPHA/GL_ONE (additive, used by Emitter light-mode
	// particles and the halo/beam/lightning effects).
	enum class BlendMode { Normal, Light };

	Renderer(int width, int height);

	int width() const { return width_; }
	int height() const { return height_; }
	void resize(int width, int height);

	// Java: Blending.setNormalMode() / setLightMode(). The state is global,
	// exactly like the GL state it stands in for: it applies to every draw
	// until it is changed again.
	void setBlendMode(BlendMode mode) { blendMode_ = mode; }
	BlendMode blendMode() const { return blendMode_; }
	void setNormalMode() { setBlendMode(BlendMode::Normal); }
	void setLightMode() { setBlendMode(BlendMode::Light); }

	// Fills the framebuffer and resets the clip rectangle (Java: glClear at
	// the start of Game.render()).
	void clear(uint16_t rgb565 = 0);

	uint16_t* pixels() { return fb_.data(); }
	const uint16_t* pixels() const { return fb_.data(); }
	uint16_t pixelAt(int x, int y) const;

	// Screen-space scissor. Java enables GL_SCISSOR_TEST only for specific
	// elements; the default is the whole screen.
	void setClip(const utils::Rect& rect);
	void resetClip();
	utils::Rect clip() const { return clip_; }

	// Java: Image.draw() -> NoosaScript.drawQuad().
	// `frame` is the source rectangle in normalised UV space (the same RectF
	// Image keeps, matching SmartTexture.uvRect); `quadWidth`/`quadHeight` are
	// Visual.width/height (the UNSCALED quad size; scale lives in `model`),
	// exactly like Image.updateVertices(). `model` is the Visual's matrix,
	// `camera` the active camera.
	void drawTexture(const Texture& texture, const utils::RectF& frame,
	                 float quadWidth, float quadHeight,
	                 const Transform2D& model, const Camera& camera,
	                 bool flipHorizontal, bool flipVertical,
	                 const Lighting& lighting);

	// Screen-space solid fill (no camera), e.g. scene backgrounds.
	void fill(const utils::Rect& rect, uint32_t argb);

	// Commit the framebuffer to the HAL in band_height chunks. Returns the
	// first HAL error, or HAL_OK. HAL_ERR_UNSUPPORTED from present() (the
	// MCU presents inside commit_band) is treated as success.
	int present();

private:
	void blendPixel(int x, int y, uint32_t argb);
	bool inClip(int x, int y) const;

	int width_;
	int height_;
	std::vector<uint16_t> fb_;
	utils::Rect clip_;
	BlendMode blendMode_ = BlendMode::Normal;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
