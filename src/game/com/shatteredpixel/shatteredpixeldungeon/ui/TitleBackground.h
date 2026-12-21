// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.TitleBackground (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   TitleBackground.java
//
// WHAT THIS IS: the animated title-screen backdrop. Six parallax layers
// (arches, two cluster layers, small far items, two mixed mid layers and small
// front items) scroll upward at different speeds, recycling images that leave
// the screen and appending new ones at the bottom. The layers are static so a
// scene transition can convert them (`convertImage`) to the new screen scale
// instead of rebuilding.
//
// PORT NOTES
//   * The four title atlases resolve through UiAtlas (Texture::get with a
//     retry). Without the HAL asset loader, placeholders with the REAL
//     dimensions (archs 1024x256, back_clusters 512x512, front_small 1024x512,
//     mid_mixed 2048x1024) keep every TextureFilm frame Java-exact.
//   * TextureCache.createGradient() is ported as GradientTexture (header
//     only): the darkness overlay keeps Java's N x 1 orientation and stop
//     colours, with the linear ramp baked across GradientTexture::kRows texels
//     and the texture marked Texture::Filter::LINEAR. scale.x divides by kRows
//     where Java divides by the stop count, so the quad stays Java's size.
//   * Java's `ArrayList<Image> ... = null` statics become vectors plus a
//     `wasInitialized` flag that stands in for Java's null checks.
//   * The constructor does everything Java's constructor does: it sets the
//     component rectangle and runs setupObjects(). No init() is needed.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class TitleBackground : public watabou::noosa::ui::Component {
public:
	// Java: public static float SCROLL_SPEED = 15f;
	inline static float SCROLL_SPEED = 15.0f;

	// Java: public TitleBackground( int width, int height )
	TitleBackground(int width, int height);

	// Java: public static void reset()
	static void reset();

	// Java: @Override public synchronized void update()
	void update() override;

	// Java frame pickers (public in Java).
	watabou::utils::RectF getArchFrame();
	watabou::utils::RectF getClusterFrame();
	watabou::utils::RectF getMidFrame();
	watabou::utils::RectF getSmallFrame();

protected:
	// Java: protected void setupObjects()
	void setupObjects();

	// Java: protected Image convertImage( Image oldImg, float newBaseScale )
	spd::Ref<watabou::noosa::Image> convertImage(
	    const spd::Ref<watabou::noosa::Image>& oldImg, float newBaseScale);

	// Java: protected void convertArchLayer( ArrayList<Image> layerList,
	//                                        Group layerGroup,
	//                                        float newBaseScale )
	void convertArchLayer(std::vector<spd::Ref<watabou::noosa::Image>>& layerList,
	                      const spd::Ref<watabou::noosa::Group>& layerGroup,
	                      float newBaseScale);

	// Java: protected void convertFloatingLayer( ArrayList<Image> layerList,
	//                                            Group layerGroup,
	//                                            float newBaseScale,
	//                                            float oldWidth )
	void convertFloatingLayer(
	    std::vector<spd::Ref<watabou::noosa::Image>>& layerList,
	    const spd::Ref<watabou::noosa::Group>& layerGroup, float newBaseScale,
	    float oldWidthValue);

private:
	void updateArchLayer(float scale, float shift);
	void updateClusterFarLayer(float scale, float shift);
	void updateClusterLayer(float scale, float shift);
	void updateMid1Layer(float scale, float shift);
	void updateMid2Layer(float scale, float shift);
	void updateFarSmallLayer(float scale, float shift);
	void updateFrontSmallLayer(float scale, float shift);

	// Replaces one of Java's per-layer "if (list == null) new ArrayList else
	// convert" pairs.
	void setupLayer(std::vector<spd::Ref<watabou::noosa::Image>>& list,
	                const spd::Ref<watabou::noosa::Group>& group, float scale);

	// Java: private float density = 1f;
	float density = 1.0f;

	// Java's static layer state.
	static spd::Ref<watabou::noosa::Group> archLayer;
	static std::vector<spd::Ref<watabou::noosa::Image>> archs;

	static std::vector<spd::Ref<watabou::noosa::Image>> clusters;
	static spd::Ref<watabou::noosa::Group> clusterLayer;

	static std::vector<spd::Ref<watabou::noosa::Image>> clustersFar;
	static spd::Ref<watabou::noosa::Group> clustersFarLayer;

	static std::vector<spd::Ref<watabou::noosa::Image>> smallFars;
	static spd::Ref<watabou::noosa::Group> smallFarLayer;

	static std::vector<spd::Ref<watabou::noosa::Image>> mids1;
	static spd::Ref<watabou::noosa::Group> mids1Layer;

	static std::vector<spd::Ref<watabou::noosa::Image>> mids2;
	static spd::Ref<watabou::noosa::Group> mids2Layer;

	static std::vector<spd::Ref<watabou::noosa::Image>> smallCloses;
	static spd::Ref<watabou::noosa::Group> smallCloseLayer;

	// Java: private static boolean wasLandscape;
	static bool wasLandscape;
	// Java: private static float oldBaseScale = 1; oldWidth = 0;
	static float oldBaseScale;
	static float oldWidth;

	// Port-only stand-in for Java's `archs == null` check.
	static bool wasInitialized;

	// Java: ArrayList<Image> toMove = new ArrayList<>();
	std::vector<spd::Ref<watabou::noosa::Image>> toMove;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
