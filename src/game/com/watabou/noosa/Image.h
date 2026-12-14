// SPD C++17 port -- com.watabou.noosa.Image (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Image.java
//
// Image is a Visual that draws a UV sub-rectangle ("frame") of a Texture. In
// the GL build that becomes a textured quad; here it becomes a
// Renderer::drawTexture() call, which keeps the same frame/width/height/
// flip/lighting semantics.
//
// NAME DEVIATIONS (C++ cannot have a field and a method with one name):
//   Java field `texture`   -> public field `texture`
//   Java method `texture()`-> `setTexture()`
//   Java field `frame`     -> protected field `frame_`
//   Java method `frame()`  -> kept: both the getter and the setters are `frame`
//                             overloads, so Java call sites still read
//                             `img.frame(...)` / `img.frame()` unchanged.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Image : public Visual {
public:
	Image();

	// Java: public Image( Image src )
	explicit Image(const Image& src);

	// Java: public Image( Object tx )
	explicit Image(const spd::Ref<Texture>& tx);

	// Java: public Image( Object tx, int left, int top, int width, int height )
	Image(const spd::Ref<Texture>& tx, int left, int top, int width, int height);

	// Java: public SmartTexture texture;
	spd::Ref<Texture> texture;

	bool flipHorizontal = false;
	bool flipVertical = false;

	// Java: public void texture( Object tx )
	void setTexture(const spd::Ref<Texture>& tx);

	// Java: public void frame( RectF frame )
	void frame(const utils::RectF& frame);
	// Java: public void frame( int left, int top, int width, int height )
	void frame(int left, int top, int width, int height);
	// Java: public RectF frame()
	utils::RectF frame() const { return frame_; }

	// Java: public void copy( Image other )
	void copy(const Image& other);

	void draw() override;
	void destroy() override;

protected:
	utils::RectF frame_;

private:
	void updateFrame();
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
