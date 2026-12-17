// SPD C++17 port -- software renderer: the bridge between noosa and the HAL.
//
// noosa draws GL geometry through NoosaScript: textured quads for Images and
// indexed triangle lists for the hand-built fans of Flare/CircleArc. The PC
// port has no GL: the HAL (src/hal/hal.h) hands us a 480x320 RGB565
// framebuffer contract with banded commits. Renderer owns that framebuffer,
// composites that geometry into it in software (nearest or bilinear sampling
// driven by Texture::filter, noosa's lighting equation, and the two blend
// functions the game actually requests), and presents it through
// hal_display_commit_band() + hal_display_present().
//
// Deliberate limitations, documented rather than hidden:
//  * sampling is NEAREST by default (SPD is pixel art); textures flagged
//    Texture::Filter::LINEAR -- the gradients Java creates through
//    TextureCache -- get bilinear interpolation with CLAMP_TO_EDGE;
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

	// Java: NoosaScript.drawElements( vertices, indices, size ) -- an indexed
	// triangle list, the primitive Flare and CircleArc submit their fans
	// through. `vertexData` is 4 floats per vertex (x, y, u, v), the same
	// interleaved layout as Java's FloatBuffer; `indexData` is a triangle list
	// and `indexCount` its length (Java's `size`, counted in indices).
	// Positions go through `model` then `camera` exactly like drawTexture();
	// u/v are interpolated across each triangle, the texel is sampled with
	// Texture::filter (nearest or bilinear) and run through the same
	// lighting + blend path, so
	// Normal/Light and the RGB565 conversion are identical to the quad path.
	// Degenerate triangles, non-finite vertices and out-of-range indices are
	// skipped; nothing is allocated. UVs outside [0,1] sample as transparent
	// border, matching drawTexture's Bitmap::get behaviour.
	void drawTriangles(const Texture& texture,
	                   const float* vertexData, int vertexCount,
	                   const uint16_t* indexData, int indexCount,
	                   const Transform2D& model, const Camera& camera,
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
