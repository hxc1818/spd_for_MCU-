// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.KeyDisplay
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   KeyDisplay.java
//
// WHAT THIS IS: the tiny key inventory drawn in the status pane. It counts the
// Notes.KeyRecord entries for the current depth (plus one black key when a
// shallower depth still has keys), lays the 3x7 key sprites out in rows inside
// its width/height, drops the most numerous types when there is no room, and
// draws them from interfaces/menu_button.png.
//
// PORT NOTES
//   * Java builds one GL vertex buffer and draws it through NoosaScript. The
//     software renderer draws one textured quad at a time, so updateVertices()
//     keeps a plain list of quads (local rect + UVs) and draw() emits them
//     through Renderer::drawTexture() with the Visual matrix applied.
//   * The LinkedHashMap<Class<? extends Key>, Integer> becomes a static table
//     of JVM binary class names (no RTTI); the order Worn, Crystal, Golden,
//     Iron is Java's.
//   * interfaces/menu_button.png resolves through UiAtlas (Texture::get with a
//     retry); without the HAL asset loader a placeholder with the real 64x16
//     dimensions keeps every uvRect Java-exact.
#pragma once

#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class KeyDisplay : public watabou::noosa::Visual {
public:
	KeyDisplay();

	// Java: public synchronized void updateKeys()
	void updateKeys();

	// Java: public int keyCount()
	int keyCount() const;

	// Java: @Override public void draw()
	void draw() override;

private:
	// One key sprite: destination rect in local space + normalised source UVs.
	struct Quad {
		float x = 0;
		float y = 0;
		float w = 0;
		float h = 0;
		watabou::utils::RectF uv;
	};

	// Java: private synchronized void updateVertices()
	void updateVertices();

	// Java: private static final LinkedHashMap<Class<? extends Key>, Integer>
	// keyMap -- slot 0 is reserved for black (missed) keys.
	static int keySlotFor(const spd::Class* type);

	std::vector<Quad> quads_;
	spd::Ref<watabou::noosa::Texture> tx_;
	bool dirty_ = true;
	std::vector<int> keys_;
	int totalKeys = 0;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
