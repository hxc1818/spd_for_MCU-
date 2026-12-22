// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoCell.
// See WndInfoCell.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoCell.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndInfoCell -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndInfoCellClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoCell",
    &kWindowClass};

levels::Level& requireLevel() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "WndInfoCell: Dungeon.level is null");
	}
	return *Dungeon::level;
}

// Java: for (CustomTilemap i : Dungeon.level.customTiles)
//           if (x in rect && y in rect && i.image(...) != null) result = i;
// Repeated for customTiles then customTerrain; the last match wins.
tiles::CustomTilemap* findCustomTilemap(levels::Level& level, int x, int y) {
	tiles::CustomTilemap* result = nullptr;
	for (const spd::Ref<tiles::CustomTilemap>& i : level.customTiles) {
		if (x >= i->tileX && x < i->tileX + i->tileW && y >= i->tileY &&
		    y < i->tileY + i->tileH) {
			if (i->image(x - i->tileX, y - i->tileY) != nullptr) {
				result = i.get();
			}
		}
	}
	if (result == nullptr) {
		for (const spd::Ref<tiles::CustomTilemap>& i : level.customTerrain) {
			if (x >= i->tileX && x < i->tileX + i->tileW && y >= i->tileY &&
			    y < i->tileY + i->tileH) {
				if (i->image(x - i->tileX, y - i->tileY) != nullptr) {
					result = i.get();
				}
			}
		}
	}
	return result;
}

}  // namespace

// Java: public static Image cellImage( int cell )
spd::Ref<watabou::noosa::Image> WndInfoCell::cellImage(int cell) {
	levels::Level& level = requireLevel();

	// Java: int tile = Dungeon.level.map[cell];
	//       if (Dungeon.level.water[cell]) tile = Terrain.WATER;
	//       else if (Dungeon.level.pit[cell]) tile = Terrain.CHASM;
	int tile = level.map[static_cast<size_t>(cell)];
	if (level.water[static_cast<size_t>(cell)]) {
		tile = levels::Terrain::WATER;
	} else if (level.pit[static_cast<size_t>(cell)]) {
		tile = levels::Terrain::CHASM;
	}

	// Java: Image customImage = null;
	spd::Ref<watabou::noosa::Image> customImage = nullptr;
	const int x = cell % level.width();
	const int y = cell / level.width();
	for (const spd::Ref<tiles::CustomTilemap>& i : level.customTiles) {
		if (x >= i->tileX && x < i->tileX + i->tileW && y >= i->tileY &&
		    y < i->tileY + i->tileH) {
			spd::Ref<watabou::noosa::Image> img =
			    i->image(x - i->tileX, y - i->tileY);
			if (img != nullptr) {
				customImage = img;
			}
		}
	}
	if (customImage == nullptr) {
		for (const spd::Ref<tiles::CustomTilemap>& i : level.customTerrain) {
			if (x >= i->tileX && x < i->tileX + i->tileW && y >= i->tileY &&
			    y < i->tileY + i->tileH) {
				spd::Ref<watabou::noosa::Image> img =
				    i->image(x - i->tileX, y - i->tileY);
				if (img != nullptr) {
					customImage = img;
				}
			}
		}
	}

	if (customImage != nullptr) {
		return customImage;
	}

	// Java: if (tile == Terrain.WATER) {
	//           Image water = new Image(Dungeon.level.waterTex());
	//           water.frame(0, 0, DungeonTilemap.SIZE, DungeonTilemap.SIZE);
	//           return water;
	//       }
	// Level::waterTex() is the asset path string in the port, so it is
	// resolved through Texture::get (a level with no water texture keeps the
	// terrain tile fallback).
	if (tile == levels::Terrain::WATER) {
		const char* waterTex = level.waterTex();
		if (waterTex != nullptr) {
			spd::Ref<watabou::noosa::Image> water =
			    spd::makeRef<watabou::noosa::Image>(
			        watabou::noosa::Texture::get(waterTex));
			water->frame(0, 0, tiles::DungeonTilemap::SIZE,
			             tiles::DungeonTilemap::SIZE);
			return water;
		}
	}
	return tiles::DungeonTerrainTilemap::tile(cell, tile);
}

// Java: public static String cellName( int cell )
std::string WndInfoCell::cellName(int cell) {
	levels::Level& level = requireLevel();

	// Java: CustomTilemap customTile = null;
	//       int x = cell % width; int y = cell / width;
	//       ... same two loops ...
	//       if (customTile != null) { x -= tileX; y -= tileY; }
	int x = cell % level.width();
	int y = cell / level.width();
	tiles::CustomTilemap* customTile = findCustomTilemap(level, x, y);
	if (customTile != nullptr) {
		x -= customTile->tileX;
		y -= customTile->tileY;
	}

	// Java: if (customTile != null && customTile.name(x, y) != null)
	//           return customTile.name(x, y);
	//       else return Dungeon.level.tileName(Dungeon.level.map[cell]);
	if (customTile != nullptr) {
		const char* name = customTile->name(x, y);
		if (name != nullptr) {
			return name;
		}
	}
	return level.tileName(level.map[static_cast<size_t>(cell)]).str();
}

// Java: public WndInfoCell( int cell )
WndInfoCell::WndInfoCell(int cell) : Window() {
	levels::Level& level = requireLevel();

	// Java: CustomTilemap customTile = null;
	//       ... the same two loops ...
	int x = cell % level.width();
	int y = cell / level.width();
	tiles::CustomTilemap* customTile = findCustomTilemap(level, x, y);
	if (customTile != nullptr) {
		x -= customTile->tileX;
		y -= customTile->tileY;
	}

	// Java: String desc = "";
	std::string desc;

	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon(cellImage(cell));
	//       titlebar.label(cellName(cell));
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->icon(cellImage(cell));
	titlebar->label(cellName(cell));

	// Java: if (customTile != null) {
	//           String customDesc = customTile.desc(x, y);
	//           if (customDesc != null) desc += customDesc;
	//           else desc += Dungeon.level.tileDesc(map[cell]);
	//       } else desc += Dungeon.level.tileDesc(map[cell]);
	const std::string tileDesc =
	    level.tileDesc(level.map[static_cast<size_t>(cell)]).str();
	if (customTile != nullptr) {
		const char* customDesc = customTile->desc(x, y);
		if (customDesc != nullptr) {
			desc += customDesc;
		} else {
			desc += tileDesc;
		}
	} else {
		desc += tileDesc;
	}

	// Java: titlebar.setRect(0, 0, WIDTH, 0);
	//       add(titlebar);
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock info = PixelScene.renderTextBlock(6);
	//       add(info);
	spd::Ref<ui::RenderedTextBlock> info =
	    spd::makeRef<ui::RenderedTextBlock>(6);
	add(info);

	// Java: for (Blob blob : Dungeon.level.blobs.values())
	//           if ((heroFOV[cell] || blob.alwaysVisible)
	//               && blob.volume > 0 && blob.cur[cell] > 0
	//               && blob.tileDesc() != null) { ... desc += blob.tileDesc(); }
	for (const spd::Ref<actors::blobs::Blob>& blob : level.blobs.values()) {
		if ((level.heroFOV[static_cast<size_t>(cell)] ||
		     blob->alwaysVisible) &&
		    blob->volume > 0 &&
		    static_cast<size_t>(cell) < blob->cur.size() &&
		    blob->cur[static_cast<size_t>(cell)] > 0 &&
		    !blob->tileDesc().empty()) {
			if (!desc.empty()) {
				desc += "\n\n";
			}
			desc += blob->tileDesc().str();
		}
	}

	// Java: info.text( desc.length() == 0 ? Messages.get(this, "nothing")
	//                                    : desc );
	info->text(desc.empty()
	               ? messages::Messages::get(&kWndInfoCellClass, "nothing")
	                     .str()
	               : desc);
	// Java: info.maxWidth(WIDTH);
	//       info.setPos(titlebar.left(), titlebar.bottom() + 2*GAP);
	info->maxWidth(WIDTH);
	info->setPos(titlebar->left(), titlebar->bottom() + 2.0f * GAP);

	// Java: resize( WIDTH, (int)info.bottom()+2 );
	resize(WIDTH, static_cast<int>(info->bottom()) + 2);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
