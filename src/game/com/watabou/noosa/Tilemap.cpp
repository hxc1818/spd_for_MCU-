// SPD C++17 port -- com.watabou.noosa.Tilemap. See Tilemap.h, including the
// GL -> software seam note (per-cell Renderer::drawTexture instead of one
// batched vertex buffer).
#include "game/com/watabou/noosa/Tilemap.h"

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Renderer.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Tilemap::Tilemap(const spd::Ref<Texture>& tx, const TextureFilm& film)
    : Visual(0, 0, 0, 0), texture(tx), tileset(film) {
	// Java:
	//   RectF r = tileset.get( 0 );
	//   cellW = tileset.width( r );
	//   cellH = tileset.height( r );
	const utils::RectF* r = tileset.get(0);
	SPD_ASSERT(r != nullptr, "Tilemap: texture film has no frame 0");
	if (r != nullptr) {
		cellW = tileset.width(*r);
		cellH = tileset.height(*r);
	}
}

void Tilemap::map(const std::vector<int>& cells, int cols) {
	// Java divides by cols unguarded (ArithmeticException on 0).
	SPD_ASSERT(cols > 0, "Tilemap::map: cols must be positive");
	if (cols <= 0) return;

	data = cells;

	mapWidth = cols;
	mapHeight = static_cast<int>(data.size()) / cols;
	size = mapWidth * mapHeight;

	width = cellW * static_cast<float>(mapWidth);
	height = cellH * static_cast<float>(mapHeight);

	// Java: quads = Quad.createSet( size ); -- no vertex buffer in the
	// software path (see the header seam note).
	updateMap();
}

spd::Ref<Image> Tilemap::image(int cellX, int cellY) {
	const int pos = cellX + mapWidth * cellY;
	if (!needsRender(pos)) {
		return nullptr;
	}
	const utils::RectF* frame = tileset.get(data[static_cast<size_t>(pos)]);
	if (frame == nullptr) {
		// Java would NPE inside Image.frame(null); the port has no exceptions,
		// so a film with a hole renders nothing.
		return nullptr;
	}
	spd::Ref<Image> img = spd::makeRef<Image>(texture);
	img->frame(*frame);
	return img;
}

void Tilemap::updateMap() {
	// Java: updated.set( 0, 0, mapWidth, mapHeight ); fullUpdate = true;
	updated.set(0, 0, mapWidth, mapHeight);
	fullUpdate = true;
}

void Tilemap::updateMapCell(int cell) {
	// Java: updated.union( cell % mapWidth, cell / mapWidth );
	// Rect::unionWith is the port's spelling of Java's mutating union(int,int).
	SPD_ASSERT(mapWidth > 0, "Tilemap::updateMapCell: no map");
	if (mapWidth <= 0) return;
	updated.unionWith(cell % mapWidth, cell / mapWidth);
}

void Tilemap::updateVertices() {
	// Java rewrites the 16-float quad for every dirty cell here and draw()
	// uploads the changed range. There is no vertex buffer to rewrite, so the
	// dirty rect is simply consumed; draw() re-walks the grid every frame.
	updated.setEmpty();
	fullUpdate = false;
}

bool Tilemap::needsRender(int pos) {
	// Java: return data[pos] >= 0; -- Java indexes unchecked (AIOOBE). With
	// exceptions disabled, an out-of-range cell is "nothing to render", the
	// same bounds policy Bitmap::get() uses.
	if (pos < 0 || static_cast<size_t>(pos) >= data.size()) return false;
	return data[static_cast<size_t>(pos)] >= 0;
}

void Tilemap::draw() {
	Visual::draw();

	if (!updated.isEmpty()) {
		updateVertices();
	}

	if (texture == nullptr) return;

	Camera* cam = camera();
	if (cam == nullptr) return;

	Renderer* renderer = Game::renderer();
	if (renderer == nullptr) return;

	const Lighting lit = lighting();

	// Java draws the whole quad set in one call; the software rasteriser has
	// no batch, so each renderable cell becomes its own textured quad in the
	// same row-major order. The model matrix is the tilemap's own transform
	// composed with the cell offset, exactly like the per-vertex x1/y1.
	for (int i = 0; i < mapHeight; i++) {
		for (int j = 0; j < mapWidth; j++) {
			const int pos = i * mapWidth + j;
			if (!needsRender(pos)) continue;

			const utils::RectF* uv = tileset.get(data[static_cast<size_t>(pos)]);
			if (uv == nullptr) continue;

			Transform2D model = matrix_;
			model.translate(static_cast<float>(j) * cellW,
			                static_cast<float>(i) * cellH);

			renderer->drawTexture(*texture, *uv, cellW, cellH, model, *cam,
			                      false, false, lit);
		}
	}
}

void Tilemap::destroy() {
	Visual::destroy();
	// Java deletes the Vertexbuffer here; there is none in the software path.
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
