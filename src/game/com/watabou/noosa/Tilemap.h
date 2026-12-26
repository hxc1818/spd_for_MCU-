// SPD C++17 port -- com.watabou.noosa.Tilemap (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Tilemap.java
//
// A Tilemap is a Visual that draws a rectangular grid of tiles, each cell
// sampling one TextureFilm frame from a shared texture. The Java class keeps a
// GL vertex buffer: map() allocates a Quad set, updateVertices() rewrites 16
// floats per cell, draw() uploads the changed range and issues one
// drawQuadSet. None of that exists here.
//
// GL -> SOFTWARE SEAM (documented, not hidden):
//   * spd::game::com::watabou::noosa::Renderer draws one textured quad at a
//     time, so draw() walks the grid and calls Renderer::drawTexture() per
//     renderable cell instead of uploading one batched buffer. The observable
//     result is the same cell placement/UV/draw order.
//   * `vertices`/`quads`/`buffer` have no C++ counterpart. `updated`,
//     `updating`, `fullUpdate` and the topLeft/bottomRight range are kept
//     because they are the dirty-tracking contract subclasses (DungeonTilemap)
//     rely on, but they no longer gate a buffer upload: every draw() re-walks
//     the grid. updateVertices() therefore only moves the dirty rect.
//   * needsRender()/image() keep Java's per-cell rules exactly.
//
// `map(int[] data, int cols)` keeps Java's name and meaning but the C++ array
// is a std::vector<int> and is COPIED (Java keeps the caller's array
// reference). Callers that later mutate their array must call map() again --
// no ported caller does.
#pragma once

#include <cstdint>
#include <type_traits>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Image;

class Tilemap : public Visual {
public:
	Tilemap(const spd::Ref<Texture>& tx, const TextureFilm& film);

	// Java: public void map( int[] data, int cols )
	virtual void map(const std::vector<int>& cells, int cols);
	template <typename T,
	          typename std::enable_if<std::is_same<T, int32_t>::value &&
	                                      !std::is_same<int32_t, int>::value,
	                                  int>::type = 0>
	void map(const std::vector<T>& cells, int cols) {
		std::vector<int> tmp(cells.size());
		for (size_t i = 0; i < cells.size(); ++i) {
			tmp[i] = static_cast<int>(cells[i]);
		}
		map(tmp, cols);
	}

	// Java: public Image image( int x, int y )
	// Returns Java's null as nullptr (a cell with no visual or no film entry).
	// NAME DEVIATION: cellX/cellY, x/y would shadow Visual::x/y.
	spd::Ref<Image> image(int cellX, int cellY);

	// Java: public synchronized void updateMap()
	virtual void updateMap();
	// Java: public synchronized void updateMapCell( int cell )
	virtual void updateMapCell(int cell);

	void draw() override;
	void destroy() override;

	// Port-only: whether a dirty rect is waiting to be consumed by draw().
	bool hasPendingUpdate() const { return !updated.isEmpty(); }
	// Port-only: whether the pending update covers the whole map.
	bool isFullUpdate() const { return fullUpdate; }

protected:
	// Java: protected boolean needsRender( int pos )
	virtual bool needsRender(int pos);

	// Java: protected SmartTexture texture; protected TextureFilm tileset;
	spd::Ref<Texture> texture;
	TextureFilm tileset;

	// Java: protected int[] data; protected int mapWidth/mapHeight/size;
	std::vector<int> data;
	int mapWidth = 0;
	int mapHeight = 0;
	int size = 0;

	// Java: private float cellW, cellH;
	float cellW = 0;
	float cellH = 0;

	// Java: protected void updateVertices() -- in the software path this only
	// consumes the dirty rect (see the seam note above).
	void updateVertices();

private:
	// Java: private volatile Rect updated; private boolean fullUpdate;
	// The GL-upload range fields (updating, topLeftUpdating,
	// bottomRightUpdating) have no software counterpart and are not carried.
	utils::Rect updated;
	bool fullUpdate = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
