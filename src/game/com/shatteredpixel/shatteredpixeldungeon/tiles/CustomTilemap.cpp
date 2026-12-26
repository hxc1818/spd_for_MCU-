// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.CustomTilemap. See the header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::noosa::Tilemap;

namespace {

// Java: private static final String TILE_X = "tileX"; ... (:145-149)
const char* const TILE_X = "tileX";
const char* const TILE_Y = "tileY";
const char* const TILE_W = "tileW";
const char* const TILE_H = "tileH";

}  // namespace

// Java: public void pos(int pos) (:42-44)
void CustomTilemap::pos(int cell) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "CustomTilemap::pos: no Dungeon.level");
	if (Dungeon::level == nullptr) return;
	pos(cell, *Dungeon::level);
}

// Java: public void pos(int pos, Level level) (:46-48)
void CustomTilemap::pos(int cell, const levels::Level& level) {
	// Java: pos( pos%level.width(), pos/level.width() ) -- a zero width throws
	// ArithmeticException there (Level::insideMap documents the same guard).
	if (level.width() == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "CustomTilemap::pos(): width is 0");
	}
	pos(cell % level.width(), cell / level.width());
}

// Java: public void pos(int tileX, int tileY) (:50-53)
void CustomTilemap::pos(int x, int y) {
	tileX = x;
	tileY = y;
}

// Java: public void setRect(int topLeft, int bottomRight) (:55-61)
void CustomTilemap::setRect(int topLeft, int bottomRight) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "CustomTilemap::setRect: no Dungeon.level");
	if (Dungeon::level == nullptr) return;
	const int levelWidth = Dungeon::level->width();
	if (levelWidth == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "CustomTilemap::setRect(): width is 0");
	}
	// Java repeats Dungeon.level.width(); it cannot change in between.
	setRect(topLeft % levelWidth, topLeft / levelWidth,
	        bottomRight % levelWidth - topLeft % levelWidth,
	        bottomRight / levelWidth - topLeft / levelWidth);
}

// Java: public void setRect(int tileX, int tileY, int tileW, int tileH)
// (:63-68)
void CustomTilemap::setRect(int x, int y, int w, int h) {
	tileX = x;
	tileY = y;
	tileW = w;
	tileH = h;
}

// Java: protected int[] mapSimpleImage(int txX, int txY, int texW) (:72-86)
std::vector<int> CustomTilemap::mapSimpleImage(int txX, int txY, int texW) {
	// Java: new int[tileW * tileH] throws NegativeArraySizeException.
	SPD_ASSERT(tileW >= 0 && tileH >= 0,
	           "CustomTilemap::mapSimpleImage: negative size");
	if (tileW < 0 || tileH < 0) return {};

	std::vector<int> data(static_cast<size_t>(tileW) *
	                          static_cast<size_t>(tileH),
	                      0);
	const int texTileWidth = texW / SIZE;
	int x = txX;
	int y = txY;
	for (size_t i = 0; i < data.size(); i++) {
		data[i] = x + (texTileWidth * y);

		x++;
		if ((x - txX) == tileW) {
			x = txX;
			y++;
		}
	}
	return data;
}

bool CustomTilemap::resolveTexture() {
	if (texture == nullptr && textureAsset != nullptr) {
		texture = watabou::noosa::Texture::get(textureAsset);
	}
	return texture != nullptr;
}

// Java: public Tilemap create() (:88-113)
spd::Ref<Tilemap> CustomTilemap::create() {
	// Java: if (vis != null && vis.alive) vis.killAndErase();
	if (vis != nullptr && vis->alive) vis->killAndErase();

	(void)resolveTexture();

	// Java: vis = new Tilemap(texture, new TextureFilm(texture, SIZE, SIZE)){...}
	SPD_ASSERT(texture != nullptr, "CustomTilemap::create: no texture");
	if (texture == nullptr) return nullptr;
	vis = spd::makeRef<CustomVisual>(*this, texture,
	                                TextureFilm(texture, SIZE, SIZE));

	// Java: vis.x = tileX*SIZE; vis.y = tileY*SIZE;
	vis->x = static_cast<float>(tileX * SIZE);
	vis->y = static_cast<float>(tileY * SIZE);
	return vis;
}

// Java: the anonymous Tilemap's updateMap() (:92-96)
void CustomTilemap::CustomVisual::updateMap() {
	owner_.updateAll(data);
	Tilemap::updateMap();
}

// Java: the anonymous Tilemap's updateMapCell(int cell) (:98-108)
void CustomTilemap::CustomVisual::updateMapCell(int cell) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "CustomTilemap::updateMapCell: no Dungeon.level");
	if (Dungeon::level == nullptr) return;
	const int levelWidth = Dungeon::level->width();
	if (levelWidth == 0) {
		spd::throwJavaException("ArithmeticException",
		                        "CustomTilemap::updateMapCell(): width is 0");
	}

	const int custX = cell % levelWidth - owner_.tileX;
	const int custY = cell / levelWidth - owner_.tileY;
	if (custX >= 0 && custY >= 0 && custX < owner_.tileW &&
	    custY < owner_.tileH) {
		if (owner_.updateCell(cell, data)) {
			// Java: super.updateMap(); -- for now the whole map is updated if
			// something changed.
			Tilemap::updateMap();
		}
	}
}

// Java: protected boolean updateCell(int cell, int[] data) (:115-117)
bool CustomTilemap::updateCell(int cell, std::vector<int>& data) {
	(void)cell;
	(void)data;
	return false;
}

// Java: protected void updateAll(int[] data) (:119-121)
void CustomTilemap::updateAll(std::vector<int>& data) {
	(void)data;
}

// Java: public boolean allowWater(int tileX, int tileY) (:124-126)
bool CustomTilemap::allowWater(int x, int y) {
	return image(x, y) == nullptr;
}

// Java: public Image image(int tileX, int tileY) (:129-135)
spd::Ref<Image> CustomTilemap::image(int x, int y) {
	if (vis == nullptr) {
		return nullptr;
	} else {
		return vis->image(x, y);
	}
}

// Java: public String name(int tileX, int tileY) (:137-139)
const char* CustomTilemap::name(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

// Java: public String desc(int tileX, int tileY) (:141-143)
const char* CustomTilemap::desc(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:151-158)
void CustomTilemap::restoreFromBundle(spd::Bundle& bundle) {
	tileX = bundle.getInt(TILE_X);
	tileY = bundle.getInt(TILE_Y);

	tileW = bundle.getInt(TILE_W);
	tileH = bundle.getInt(TILE_H);
}

// Java: @Override public void storeInBundle(Bundle bundle) (:160-167)
void CustomTilemap::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(TILE_X, tileX);
	bundle.putInt(TILE_Y, tileY);

	bundle.putInt(TILE_W, tileW);
	bundle.putInt(TILE_H, tileH);
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
