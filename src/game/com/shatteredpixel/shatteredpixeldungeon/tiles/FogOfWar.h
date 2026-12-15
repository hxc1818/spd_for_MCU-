// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.tiles.FogOfWar
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.java
//
// FogOfWar is an Image whose texture is a low-resolution fog mask: one texel
// block per dungeon cell (PIX_PER_TILE = 2 => a 2x2 block per cell), tinted by
// the cell's visibility. Visible cells are transparent, visited/mapped cells
// are partially dark, unknown cells are opaque black. Wall cells darken only
// the half that faces the camera, which is why the fill is split into
// fillLeft/fillRight/fillCell.
//
// PORTS AND SEAMS
//   * Pixmap -> spd::Bitmap. The Java code rotates ARGB to Pixmap's RGBA
//     storage order before filling; Bitmap is 0xAARRGGBB, so the colour goes in
//     unchanged (the rotation was a storage-format detail, not a visual one).
//   * TextureCache.create/remove -> a file-local cache in FogOfWar.cpp, keyed
//     by the same "FogOfWar<w>x<h>" string Java builds. DELIBERATE DEVIATION:
//     Java's destroy() calls TextureCache.remove(FogOfWar.class) while create()
//     used the String key, so the Java entry is never removed (a leak). The
//     port removes the key it actually created.
//   * SPDSettings.brightness() -> the public `brightnessProvider` function
//     pointer. nullptr means Java's default, 0 (SPDSettings.java:93 reads
//     getInt(KEY_BRIGHTNESS, 0, -2, 2)); the settings UI is a later wave.
//   * Java's private boolean[] visible/visited/mapped fields would hide
//     Gizmo.visible, so they are visibleCells_/visitedCells_/mappedCells_ while
//     updateTexture() runs.
//
// The class keeps Java's map dimensions, the power-of-two texture size, the
// dirty-rect queue, and the per-cell reads of Dungeon.level (map,
// discoverable, heroFOV, visited, mapped).
#pragma once

#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class FogOfWar : public spd::game::com::watabou::noosa::Image {
public:
	// Java: private static final int PIX_PER_TILE = 2; ("should be divisible by 2")
	static constexpr int PIX_PER_TILE = 2;

	// Java: public FogOfWar( int mapWidth, int mapHeight )
	FogOfWar(int mapWidth, int mapHeight);

	// SEAM: SPDSettings.brightness() (see the header note). nullptr is the
	// Java default of 0; a test or the settings UI installs a provider.
	using BrightnessProvider = int (*)();
	static BrightnessProvider brightnessProvider;

	// Java: public synchronized void updateFog()
	void updateFog();
	// Java: public synchronized void updateFog( Rect update )
	void updateFog(const spd::game::com::watabou::utils::Rect& update);
	// Java: public synchronized void updateFog( int cell, int radius )
	void updateFog(int cell, int radius);
	// Java: public synchronized void updateFogArea( int x, int y, int w, int h )
	void updateFogArea(int areaX, int areaY, int areaW, int areaH);

	void draw() override;
	void destroy() override;

	// Port-only accessors: the Java fields are private and the tests need to
	// pin the texture geometry and the coalesced dirty rects.
	int mapWidth() const { return mapWidth_; }
	int mapHeight() const { return mapHeight_; }
	int mapLength() const { return mapLength_; }
	int pixelWidth() const { return pWidth_; }
	int pixelHeight() const { return pHeight_; }
	int textureWidth() const { return width2_; }
	int textureHeight() const { return height2_; }
	int pendingUpdates() const { return static_cast<int>(toUpdate_.size()); }
	const std::vector<spd::game::com::watabou::utils::Rect>& pendingUpdateRects()
	    const { return toUpdate_; }

private:
	// Java: private synchronized void moveToUpdating()
	void moveToUpdating();

	// Java: private void updateTexture( boolean[] visible, boolean[] visited,
	//                                   boolean[] mapped )
	// NAME DEVIATION: the parameters are visibleCells/visitedCells/mappedCells,
	// `visible` would shadow Gizmo.visible.
	void updateTexture(const spd::game::com::watabou::utils::BoolArray& visibleCells,
	                   const spd::game::com::watabou::utils::BoolArray& visitedCells,
	                   const spd::game::com::watabou::utils::BoolArray& mappedCells);

	// Java: private boolean wall( int cell )
	bool wall(int cell);

	// Java: private int getCellFog( int... cells ) / getCellFog( int cell )
	int getCellFog(int cell);
	int getCellFog(std::initializer_list<int> cells);

	// Java: private void fillLeft/fillRight/fillCell( Pixmap, x, y, color )
	void fillLeft(spd::game::com::watabou::noosa::Bitmap& fog, int cellX,
	              int cellY, int color);
	void fillRight(spd::game::com::watabou::noosa::Bitmap& fog, int cellX,
	               int cellY, int color);
	void fillCell(spd::game::com::watabou::noosa::Bitmap& fog, int cellX,
	              int cellY, int color);

	int mapWidth_ = 0;
	int mapHeight_ = 0;
	int mapLength_ = 0;

	int pWidth_ = 0;
	int pHeight_ = 0;

	int width2_ = 0;
	int height2_ = 0;

	std::vector<spd::game::com::watabou::utils::Rect> toUpdate_;
	std::vector<spd::game::com::watabou::utils::Rect> updating_;

	// Java's boolean[] fields, non-owning pointers valid only for the duration
	// of updateTexture() (the level owns the arrays).
	const spd::game::com::watabou::utils::BoolArray* visibleCells_ = nullptr;
	const spd::game::com::watabou::utils::BoolArray* visitedCells_ = nullptr;
	const spd::game::com::watabou::utils::BoolArray* mappedCells_ = nullptr;

	// Java: the TextureCache key ("FogOfWar" + width2 + "x" + height2), kept
	// so destroy() removes the same entry.
	std::string cacheKey_;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
