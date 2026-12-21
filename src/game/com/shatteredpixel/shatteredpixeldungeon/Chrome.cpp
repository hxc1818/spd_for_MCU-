// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Chrome.
// See Chrome.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"

#include <cstdint>
#include <map>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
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

// One chrome.png slice: Java's `new NinePatch( Asset, x, y, w, h, ... )`
// source rectangle in the 128x64 interfaces/chrome.png.
struct Slice {
	int x;
	int y;
	int w;
	int h;
};

// One style: the 9-patch margins and the chrome.png slice (Chrome.java's
// contract) plus the three colours the procedural fallback paints -- outer
// border, one-pixel rim, interior fill.
struct Style {
	Margins margins;
	Slice slice;
	uint32_t border;
	uint32_t rim;
	uint32_t fill;
};

// Chrome.java :47-83, one row per Type in enum order: the exact source
// rectangle and margins from each `new NinePatch( Asset, ... )` call, plus
// the fallback colours the headless build paints.
Style styleOf(Chrome::Type type) {
	switch (type) {
	case Chrome::Type::TOAST:
		// Java: new NinePatch( Asset, 20, 0, 9, 9, 4 )
		return {{4, 4, 4, 4}, {20, 0, 9, 9},
		        0xFF1A1A1A, 0xFF3A3A3A, 0xB0101010};
	case Chrome::Type::TOAST_TR:
		// Java: case TOAST_TR: case GREY_BUTTON_TR:
		//       new NinePatch( Asset, 20, 9, 9, 9, 4 )
		return {{4, 4, 4, 4}, {20, 9, 9, 9},
		        0xFF1A1A1A, 0xFF343434, 0x90101010};
	case Chrome::Type::TOAST_TR_HEAVY:
		// Java: new NinePatch( Asset, 29, 9, 9, 9, 4 )
		return {{4, 4, 4, 4}, {29, 9, 9, 9},
		        0xFF0E0E0E, 0xFF2A2A2A, 0xD0101010};
	case Chrome::Type::TOAST_WHITE:
		// Java: new NinePatch( Asset, 29, 0, 9, 9, 4 )
		return {{4, 4, 4, 4}, {29, 0, 9, 9},
		        0xFFE8E8E8, 0xFFFFFFFF, 0xC0F0F0F0};
	case Chrome::Type::WINDOW:
		// Java: new NinePatch( Asset, 0, 0, 20, 20, 6 )
		return {{6, 6, 6, 6}, {0, 0, 20, 20},
		        0xFFC8A24A, 0xFF8A6A2A, 0xFF2B2F3A};
	case Chrome::Type::WINDOW_SILVER:
		// Java: new NinePatch( Asset, 86, 0, 22, 22, 7 )
		return {{7, 7, 7, 7}, {86, 0, 22, 22},
		        0xFFC0C4CC, 0xFF80858D, 0xFF33373D};
	case Chrome::Type::RED_BUTTON:
		// Java: new NinePatch( Asset, 38, 0, 6, 6, 2 )
		return {{2, 2, 2, 2}, {38, 0, 6, 6},
		        0xFFE05050, 0xFFFF9090, 0xFF8B1A1A};
	case Chrome::Type::GREY_BUTTON:
		// Java: new NinePatch( Asset, 38, 6, 6, 6, 2 )
		return {{2, 2, 2, 2}, {38, 6, 6, 6},
		        0xFF9A9A9A, 0xFFC0C0C0, 0xFF5A5A5A};
	case Chrome::Type::GREY_BUTTON_TR:
		// Java: shares the TOAST_TR slice (20, 9, 9, 9) with margin 4.
		return {{4, 4, 4, 4}, {20, 9, 9, 9},
		        0xFF8A8A8A, 0xFFB0B0B0, 0xA05A5A5A};
	case Chrome::Type::TAG:
		// Java: new NinePatch( Asset, 22, 18, 16, 14, 3 )
		return {{3, 3, 3, 3}, {22, 18, 16, 14},
		        0xFF6A5A3A, 0xFF8A7A4A, 0xFF3A3226};
	case Chrome::Type::GEM:
		// Java: new NinePatch( Asset, 0, 32, 32, 32, 13 )
		return {{13, 13, 13, 13}, {0, 32, 32, 32},
		        0xFF3A6A8A, 0xFF6AAAD0, 0xFF1A2A3A};
	case Chrome::Type::SCROLL:
		// Java: new NinePatch( Asset, 32, 32, 32, 32, 5, 11, 5, 11 )
		// -- the one asymmetric-margin row: horizontal 5, vertical 11.
		return {{5, 11, 5, 11}, {32, 32, 32, 32},
		        0xFF8A6A3A, 0xFFC8A870, 0xFFE8D8B0};
	case Chrome::Type::TAB_SET:
		// Java: new NinePatch( Asset, 64, 0, 20, 20, 6 )
		return {{6, 6, 6, 6}, {64, 0, 20, 20},
		        0xFF4A4A4A, 0xFF6A6A6A, 0xFF2A2A2A};
	case Chrome::Type::TAB_SELECTED:
		// Java: new NinePatch( Asset, 65, 22, 8, 13, 3, 7, 3, 5 )
		return {{3, 7, 3, 5}, {65, 22, 8, 13},
		        0xFFC8A24A, 0xFFE8C870, 0xFF3A3428};
	case Chrome::Type::TAB_UNSELECTED:
		// Java: new NinePatch( Asset, 75, 22, 8, 13, 3, 7, 3, 5 )
		return {{3, 7, 3, 5}, {75, 22, 8, 13},
		        0xFF5A5A5A, 0xFF7A7A7A, 0xFF262626};
	case Chrome::Type::BLANK:
		// Java: new NinePatch( Asset, 45, 0, 1, 1, 0, 0, 0, 0 )
		return {{0, 0, 0, 0}, {45, 0, 1, 1},
		        0x00000000, 0x00000000, 0x00000000};
	}
	return {{0, 0, 0, 0}, {0, 0, 1, 1}, 0x00000000, 0x00000000, 0x00000000};
}

// Deterministic fallback for one chrome.png slice: the whole margin band is
// border, then one rim ring, then fill. Sizing keeps two interior pixels per
// axis beyond the margins (w = marginHor + 4), which satisfies the NinePatch
// requirement w >= marginLeft + marginRight + 2 and leaves a fill pixel that
// is not rim.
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

	// Java: NinePatch( Asset, ... ) -> TextureCache.get( Asset ). UiAtlas is
	// the retrying form of that lookup: it upgrades to the real
	// interfaces/chrome.png as soon as the asset loader provides it, and its
	// neutral stand-in is never mistaken for the art.
	const spd::Ref<Texture>& atlas =
	    ui::uiAtlas(Assets::Interfaces::CHROME);
	if (!ui::uiAtlasIsFallback(Assets::Interfaces::CHROME, atlas)) {
		const Slice& s = style.slice;
		return spd::makeRef<watabou::noosa::NinePatch>(
		    atlas, s.x, s.y, s.w, s.h, style.margins.left, style.margins.top,
		    style.margins.right, style.margins.bottom);
	}

	// Headless fallback: a deterministic procedural texture per Type. It is
	// used only while UiAtlas has no real chrome.png; the next get() after the
	// asset arrives samples the atlas instead.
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
