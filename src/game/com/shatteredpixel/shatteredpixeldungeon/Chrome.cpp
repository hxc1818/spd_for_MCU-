// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Chrome.
// See Chrome.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"

#include <cstdint>
#include <map>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

struct Margins {
	int left;
	int top;
	int right;
	int bottom;
};

// One placeholder style: the 9-patch margins (Chrome.java's contract) plus
// the three colours the procedural bitmap paints -- outer border, one-pixel
// rim, interior fill.
struct Style {
	Margins margins;
	uint32_t border;
	uint32_t rim;
	uint32_t fill;
};

Style styleOf(Chrome::Type type) {
	switch (type) {
	case Chrome::Type::TOAST:
		// translucent dark toast
		return {{4, 4, 4, 4}, 0xFF1A1A1A, 0xFF3A3A3A, 0xB0101010};
	case Chrome::Type::TOAST_TR:
		return {{4, 4, 4, 4}, 0xFF1A1A1A, 0xFF343434, 0x90101010};
	case Chrome::Type::TOAST_TR_HEAVY:
		return {{4, 4, 4, 4}, 0xFF0E0E0E, 0xFF2A2A2A, 0xD0101010};
	case Chrome::Type::TOAST_WHITE:
		return {{4, 4, 4, 4}, 0xFFE8E8E8, 0xFFFFFFFF, 0xC0F0F0F0};
	case Chrome::Type::WINDOW:
		// dark slate panel with a warm gold border
		return {{6, 6, 6, 6}, 0xFFC8A24A, 0xFF8A6A2A, 0xFF2B2F3A};
	case Chrome::Type::WINDOW_SILVER:
		// slate panel with a silver border
		return {{7, 7, 7, 7}, 0xFFC0C4CC, 0xFF80858D, 0xFF33373D};
	case Chrome::Type::RED_BUTTON:
		// crimson body with a lighter rim
		return {{2, 2, 2, 2}, 0xFFE05050, 0xFFFF9090, 0xFF8B1A1A};
	case Chrome::Type::GREY_BUTTON:
		return {{2, 2, 2, 2}, 0xFF9A9A9A, 0xFFC0C0C0, 0xFF5A5A5A};
	case Chrome::Type::GREY_BUTTON_TR:
		return {{4, 4, 4, 4}, 0xFF8A8A8A, 0xFFB0B0B0, 0xA05A5A5A};
	case Chrome::Type::TAG:
		return {{3, 3, 3, 3}, 0xFF6A5A3A, 0xFF8A7A4A, 0xFF3A3226};
	case Chrome::Type::GEM:
		return {{13, 13, 13, 13}, 0xFF3A6A8A, 0xFF6AAAD0, 0xFF1A2A3A};
	case Chrome::Type::SCROLL:
		// parchment: horizontal margins 5, vertical margins 11
		return {{5, 11, 5, 11}, 0xFF8A6A3A, 0xFFC8A870, 0xFFE8D8B0};
	case Chrome::Type::TAB_SET:
		return {{6, 6, 6, 6}, 0xFF4A4A4A, 0xFF6A6A6A, 0xFF2A2A2A};
	case Chrome::Type::TAB_SELECTED:
		return {{3, 7, 3, 5}, 0xFFC8A24A, 0xFFE8C870, 0xFF3A3428};
	case Chrome::Type::TAB_UNSELECTED:
		return {{3, 7, 3, 5}, 0xFF5A5A5A, 0xFF7A7A7A, 0xFF262626};
	case Chrome::Type::BLANK:
		// fully transparent overlay
		return {{0, 0, 0, 0}, 0x00000000, 0x00000000, 0x00000000};
	}
	return {{0, 0, 0, 0}, 0x00000000, 0x00000000, 0x00000000};
}

// Deterministic placeholder for one chrome.png slice: the whole margin band
// is border, then one rim ring, then fill. Sizing keeps two interior pixels
// per axis beyond the margins (w = marginHor + 4), which satisfies the
// NinePatch requirement w >= marginLeft + marginRight + 2 and leaves a fill
// pixel that is not rim.
spd::Ref<Texture> buildTexture(const Style& style) {
	const Margins& m = style.margins;
	const int w = m.left + m.right + 4;
	const int h = m.top + m.bottom + 4;
	const int innerW = w - m.left - m.right;
	const int innerH = h - m.top - m.bottom;

	auto bmp = spd::makeRef<Bitmap>(w, h);
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			uint32_t color;
			if (x < m.left || x >= w - m.right ||
			    y < m.top || y >= h - m.bottom) {
				color = style.border;
			} else {
				const int ix = x - m.left;
				const int iy = y - m.top;
				const int dx = ix < innerW - 1 - ix ? ix : innerW - 1 - ix;
				const int dy = iy < innerH - 1 - iy ? iy : innerH - 1 - iy;
				const int d = dx < dy ? dx : dy;
				color = d == 0 ? style.rim : style.fill;
			}
			bmp->set(x, y, color);
		}
	}
	return spd::makeRef<Texture>(bmp);
}

std::map<Chrome::Type, spd::Ref<Texture>>& textureCache() {
	// Function-local static: no static-initialisation-order dependency, and
	// the cache lives for the whole program like Java's texture cache.
	static std::map<Chrome::Type, spd::Ref<Texture>> cache;
	return cache;
}

}  // namespace

spd::Ref<watabou::noosa::NinePatch> Chrome::get(Type type) {
	const Style style = styleOf(type);

	auto& cache = textureCache();
	auto it = cache.find(type);
	if (it == cache.end()) {
		it = cache.emplace(type, buildTexture(style)).first;
	}

	// Each caller gets its own NinePatch (Java returns `new NinePatch(...)`),
	// sharing only the cached texture.
	return spd::makeRef<watabou::noosa::NinePatch>(
	    it->second, style.margins.left, style.margins.top,
	    style.margins.right, style.margins.bottom);
}

void Chrome::resetCache() {
	textureCache().clear();
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
