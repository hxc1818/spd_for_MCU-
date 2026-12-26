// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.tiles.CustomTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   CustomTilemap.java (168 lines)
//
// CustomTilemap is the abstract Bundlable helper behind a level's custom
// tiles: a rectangular block of the level map (tileX/tileY + tileW/tileH)
// drawn by its own Tilemap visual. Concrete subclasses (boss levels, quest
// rooms, the carpet, ...) live in levels/ and are not ported here; Level.h
// forward-declares this class for its customTiles/customTerrain/customWalls
// lists.
//
// PORT NOTES
//   * Java's `protected Object texture` holds either an asset name (String)
//     or a Texture. Assets/TextureCache are unported, so the field is a
//     spd::Ref<Texture> and a subclass supplies an already-loaded texture.
//   * Java's anonymous Tilemap subclass in create() (:90-109) becomes the
//     named nested CustomVisual, which forwards to the same updateAll/
//     updateCell hooks.
//   * name()/desc() return Java String or null; nullptr is the port's null
//     (the same convention Level::tilesTex() uses).
//   * tileX/tileY/tileW/tileH are public fields in Java and stay public.
#pragma once

#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Tilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {
class Level;
}  // namespace levels

namespace tiles {

class CustomTilemap : public spd::Bundlable {
public:
	// Java: protected static final int SIZE = DungeonTilemap.SIZE; (:34)
	static constexpr int SIZE = DungeonTilemap::SIZE;

	// Java: public int tileX, tileY; (:36) -- x and y coords for the texture
	// within a level.
	int tileX = 0;
	int tileY = 0;
	// Java: public int tileW = 1, tileH = 1; (:37) -- size in tiles.
	int tileW = 1;
	int tileH = 1;

	CustomTilemap() = default;
	~CustomTilemap() override = default;

	// Java: public void pos(int pos) (:42-44)
	void pos(int cell);
	// Java: public void pos(int pos, Level level) (:46-48)
	void pos(int cell, const levels::Level& level);
	// Java: public void pos(int tileX, int tileY) (:50-53)
	// NAME DEVIATION: x/y for the parameters, which would shadow the fields.
	void pos(int x, int y);

	// Java: public void setRect(int topLeft, int bottomRight) (:55-61)
	void setRect(int topLeft, int bottomRight);
	// Java: public void setRect(int tileX, int tileY, int tileW, int tileH)
	// (:63-68). NAME DEVIATION: x/y/w/h, the parameters would shadow fields.
	void setRect(int x, int y, int w, int h);

	// Java: public Tilemap create() (:88-113). Virtual because Java lets
	// subclasses override it (Carpet does).
	virtual spd::Ref<spd::game::com::watabou::noosa::Tilemap> create();

	// Port-only: lazily load `texture` from `textureAsset` (no-op when
	// already loaded or no asset loader is installed).
	bool resolveTexture();

	// Java: public boolean allowWater(int tileX, int tileY) (:124-126)
	bool allowWater(int x, int y);
	// Java: public Image image(int tileX, int tileY) (:129-135)
	spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

	// Java: public String name(int tileX, int tileY) (:137-139) /
	// public String desc(int tileX, int tileY) (:141-143). nullptr is Java's
	// null; both are virtual because subclasses override them.
	virtual const char* name(int x, int y);
	virtual const char* desc(int x, int y);

	// Bundlable (:151-167) with Java's exact key names. javaClassName() stays
	// pure: only concrete subclasses can name themselves.
	void restoreFromBundle(spd::Bundle& bundle) override;
	void storeInBundle(spd::Bundle& bundle) const override;

protected:
	// Java: protected Object texture; (:39) -- see the port note.
	spd::Ref<spd::game::com::watabou::noosa::Texture> texture;
	// Port-only: logical asset path resolved lazily by resolveTexture().
	const char* textureAsset = nullptr;
	// Java: protected Tilemap vis = null; (:40)
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> vis;

	// Java: protected int[] mapSimpleImage(int txX, int txY, int texW)
	// (:72-86) -- assumes tileW/tileH are already set.
	std::vector<int> mapSimpleImage(int txX, int txY, int texW);

	// Java: protected boolean updateCell(int cell, int[] data) (:115-117)
	// Returns true when something changed. Virtual: subclasses override it.
	virtual bool updateCell(int cell, std::vector<int>& data);
	// Java: protected void updateAll(int[] data) (:119-121)
	virtual void updateAll(std::vector<int>& data);

private:
	// Java's anonymous Tilemap subclass in create() (:90-109): the tilemap's
	// dirty-map callbacks are forwarded to the owning CustomTilemap, which is
	// why this has to be a nested class (it needs the protected hooks).
	class CustomVisual : public spd::game::com::watabou::noosa::Tilemap {
	public:
		CustomVisual(CustomTilemap& owner,
		             const spd::Ref<spd::game::com::watabou::noosa::Texture>& tx,
		             const spd::game::com::watabou::noosa::TextureFilm& film)
		    : Tilemap(tx, film), owner_(owner) {}

		void updateMap() override;
		void updateMapCell(int cell) override;

	private:
		CustomTilemap& owner_;
	};
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
