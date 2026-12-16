// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.ui.Icons.
// See Icons.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::RectF;

// Java: TextureCache.get( Assets.Interfaces.ICONS ). The real 256x128 sheet
// loads through BitmapCache when the HAL asset loader is installed; without it
// (headless tests) a grey placeholder of exactly that size keeps every
// normalised UV rect valid.
const spd::Ref<Texture>& iconAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::ICONS);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(256, 128, 0xFF808080u));
	return fallback;
}

// Java: SmartTexture.uvRectBySize( x, y, w, h ).
RectF uvRectBySize(const Texture& tex, int x, int y, int w, int h) {
	float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
	tex.uvRect(x, y, x + w, y + h, u0, v0, u1, v1);
	return RectF(u0, v0, u1, v1);
}

// Java: private static int runTypeOfsX() (:500-502).
int runTypeOfsX() { return Dungeon::daily ? 64 : 0; }

// Java: private static int runTypeOfsY() (:504-511).
int runTypeOfsY() {
	if ((Dungeon::daily && Dungeon::dailyReplay) ||
	    (!Dungeon::daily && !Dungeon::customSeedText.empty())) {
		return 8;
	}
	return 0;
}

}  // namespace

spd::Ref<Image> get(Icons type) {
	spd::Ref<Image> icon = spd::makeRef<Image>(iconAtlas());
	switch (type) {
		case Icons::ENTER:
			icon->frame(uvRectBySize(*icon->texture, 0, 0, 16, 16));
			break;
		case Icons::GOLD:
			icon->frame(uvRectBySize(*icon->texture, 17, 0, 17, 16));
			break;
		case Icons::RANKINGS:
			icon->frame(uvRectBySize(*icon->texture, 34, 0, 17, 16));
			break;
		case Icons::BADGES:
			icon->frame(uvRectBySize(*icon->texture, 51, 0, 16, 16));
			break;
		case Icons::NEWS:
			icon->frame(uvRectBySize(*icon->texture, 68, 0, 16, 15));
			break;
		case Icons::CHANGES:
			icon->frame(uvRectBySize(*icon->texture, 85, 0, 15, 15));
			break;
		case Icons::PREFS:
			icon->frame(uvRectBySize(*icon->texture, 102, 0, 14, 14));
			break;
		case Icons::SHPX:
			icon->frame(uvRectBySize(*icon->texture, 119, 0, 16, 16));
			break;
		case Icons::JOURNAL:
			icon->frame(uvRectBySize(*icon->texture, 136, 0, 17, 15));
			break;
		case Icons::EXIT:
			icon->frame(uvRectBySize(*icon->texture, 0, 16, 15, 11));
			break;
		case Icons::DISPLAY:
			if (!scenes::PixelScene::landscape()) {
				return get(Icons::DISPLAY_PORT);
			} else {
				return get(Icons::DISPLAY_LAND);
			}
		case Icons::DISPLAY_PORT:
			icon->frame(uvRectBySize(*icon->texture, 16, 16, 12, 16));
			break;
		case Icons::DISPLAY_LAND:
			icon->frame(uvRectBySize(*icon->texture, 32, 16, 16, 12));
			break;
		case Icons::DATA:
			icon->frame(uvRectBySize(*icon->texture, 48, 16, 14, 15));
			break;
		case Icons::AUDIO:
			icon->frame(uvRectBySize(*icon->texture, 64, 16, 14, 14));
			break;
		case Icons::LANGS:
			icon->frame(uvRectBySize(*icon->texture, 80, 16, 14, 11));
			break;
		case Icons::CONTROLLER:
			icon->frame(uvRectBySize(*icon->texture, 96, 16, 16, 12));
			break;
		case Icons::KEYBOARD:
			icon->frame(uvRectBySize(*icon->texture, 112, 16, 15, 12));
			break;
		case Icons::STATS:
			icon->frame(uvRectBySize(*icon->texture, 128, 16, 16, 13));
			break;
		case Icons::CHALLENGE_GREY:
			icon->frame(uvRectBySize(*icon->texture, 144, 16, 15, 12));
			break;
		case Icons::SCROLL_GREY:
			icon->frame(uvRectBySize(*icon->texture, 160, 16, 15, 14));
			break;
		case Icons::SEED:
			icon->frame(uvRectBySize(*icon->texture, 176, 16, 15, 10));
			break;
		case Icons::LEFTARROW:
			icon->frame(uvRectBySize(*icon->texture, 192, 16, 14, 9));
			break;
		case Icons::RIGHTARROW:
			icon->frame(uvRectBySize(*icon->texture, 208, 16, 14, 9));
			break;
		case Icons::CALENDAR:
			icon->frame(uvRectBySize(*icon->texture, 224, 16, 15, 12));
			break;
		case Icons::CHEVRON:
			icon->frame(uvRectBySize(*icon->texture, 240, 16, 13, 10));
			break;
		case Icons::SHUFFLE:
			icon->frame(uvRectBySize(*icon->texture, 240, 32, 15, 12));
			break;
		case Icons::TARGET:
			icon->frame(uvRectBySize(*icon->texture, 0, 32, 16, 16));
			break;
		case Icons::INFO:
			icon->frame(uvRectBySize(*icon->texture, 16, 32, 14, 14));
			break;
		case Icons::WARNING:
			icon->frame(uvRectBySize(*icon->texture, 32, 32, 14, 14));
			break;
		case Icons::UNCHECKED:
			icon->frame(uvRectBySize(*icon->texture, 48, 32, 12, 12));
			break;
		case Icons::CHECKED:
			icon->frame(uvRectBySize(*icon->texture, 64, 32, 12, 12));
			break;
		case Icons::CLOSE:
			icon->frame(uvRectBySize(*icon->texture, 80, 32, 11, 11));
			break;
		case Icons::PLUS:
			icon->frame(uvRectBySize(*icon->texture, 96, 32, 11, 11));
			break;
		case Icons::REPEAT:
			icon->frame(uvRectBySize(*icon->texture, 112, 32, 11, 11));
			break;
		case Icons::ARROW:
			icon->frame(uvRectBySize(*icon->texture, 128, 32, 11, 11));
			break;
		case Icons::CHALLENGE_COLOR:
			icon->frame(uvRectBySize(*icon->texture, 144, 32, 15, 12));
			break;
		case Icons::SCROLL_COLOR:
			icon->frame(uvRectBySize(*icon->texture, 160, 32, 15, 14));
			break;
		case Icons::COPY:
			icon->frame(uvRectBySize(*icon->texture, 176, 32, 13, 13));
			break;
		case Icons::PASTE:
			icon->frame(uvRectBySize(*icon->texture, 192, 32, 13, 13));
			break;
		case Icons::BACKPACK_LRG:
			icon->frame(uvRectBySize(*icon->texture, 0, 48, 16, 16));
			break;
		case Icons::TALENT:
			icon->frame(uvRectBySize(*icon->texture, 16, 48, 13, 13));
			break;
		case Icons::MAGNIFY:
			icon->frame(uvRectBySize(*icon->texture, 32, 48, 14, 14));
			break;
		case Icons::SNAKE:
			icon->frame(uvRectBySize(*icon->texture, 48, 48, 9, 13));
			break;
		case Icons::BUFFS:
			icon->frame(uvRectBySize(*icon->texture, 64, 48, 16, 15));
			break;
		case Icons::CATALOG:
			icon->frame(uvRectBySize(*icon->texture, 80, 48, 13, 16));
			break;
		case Icons::ALCHEMY:
			icon->frame(uvRectBySize(*icon->texture, 96, 48, 16, 16));
			break;
		case Icons::GRASS:
			icon->frame(uvRectBySize(*icon->texture, 112, 48, 16, 16));
			break;
		case Icons::STAIRS:
			icon->frame(uvRectBySize(*icon->texture, 0, 64, 15, 16));
			break;
		case Icons::STAIRS_CHASM:
			icon->frame(uvRectBySize(*icon->texture, 16, 64, 15, 16));
			break;
		case Icons::STAIRS_WATER:
			icon->frame(uvRectBySize(*icon->texture, 32, 64, 15, 16));
			break;
		case Icons::STAIRS_GRASS:
			icon->frame(uvRectBySize(*icon->texture, 48, 64, 15, 16));
			break;
		case Icons::STAIRS_DARK:
			icon->frame(uvRectBySize(*icon->texture, 64, 64, 15, 16));
			break;
		case Icons::STAIRS_LARGE:
			icon->frame(uvRectBySize(*icon->texture, 80, 64, 15, 16));
			break;
		case Icons::STAIRS_TRAPS:
			icon->frame(uvRectBySize(*icon->texture, 96, 64, 15, 16));
			break;
		case Icons::STAIRS_SECRETS:
			icon->frame(uvRectBySize(*icon->texture, 112, 64, 15, 16));
			break;
		case Icons::WELL_HEALTH:
			icon->frame(uvRectBySize(*icon->texture, 128, 64, 16, 16));
			break;
		case Icons::WELL_AWARENESS:
			icon->frame(uvRectBySize(*icon->texture, 144, 64, 16, 16));
			break;
		case Icons::SACRIFICE_ALTAR:
			icon->frame(uvRectBySize(*icon->texture, 160, 64, 16, 16));
			break;
		case Icons::DISTANT_WELL:
			icon->frame(uvRectBySize(*icon->texture, 176, 64, 16, 16));
			break;
		case Icons::SKULL:
			icon->frame(uvRectBySize(*icon->texture, 0, 80, 8, 8));
			break;
		case Icons::BUSY:
			icon->frame(uvRectBySize(*icon->texture, 8, 80, 8, 8));
			break;
		case Icons::COMPASS:
			icon->frame(uvRectBySize(*icon->texture, 0, 88, 7, 5));
			break;
		case Icons::SLEEP:
			icon->frame(uvRectBySize(*icon->texture, 7, 88, 9, 8));
			break;
		case Icons::ALERT:
			icon->frame(uvRectBySize(*icon->texture, 16, 80, 8, 8));
			break;
		case Icons::LOST:
			icon->frame(uvRectBySize(*icon->texture, 24, 80, 8, 8));
			break;
		case Icons::INVESTIGATE:
			icon->frame(uvRectBySize(*icon->texture, 16, 88, 8, 8));
			break;
		case Icons::DEPTH:
			icon->frame(uvRectBySize(*icon->texture, 32 + runTypeOfsX(), 80 + runTypeOfsY(), 6, 7));
			break;
		case Icons::DEPTH_CHASM:
			icon->frame(uvRectBySize(*icon->texture, 40 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_WATER:
			icon->frame(uvRectBySize(*icon->texture, 48 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_GRASS:
			icon->frame(uvRectBySize(*icon->texture, 56 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_DARK:
			icon->frame(uvRectBySize(*icon->texture, 64 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_LARGE:
			icon->frame(uvRectBySize(*icon->texture, 72 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_TRAPS:
			icon->frame(uvRectBySize(*icon->texture, 80 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::DEPTH_SECRETS:
			icon->frame(uvRectBySize(*icon->texture, 88 + runTypeOfsX(), 80 + runTypeOfsY(), 7, 7));
			break;
		case Icons::CHAL_COUNT:
			icon->frame(uvRectBySize(*icon->texture, 160, 80, 7, 7));
			break;
		case Icons::COIN_SML:
			icon->frame(uvRectBySize(*icon->texture, 168, 80, 7, 7));
			break;
		case Icons::ENERGY_SML:
			icon->frame(uvRectBySize(*icon->texture, 168, 88, 8, 7));
			break;
		case Icons::BACKPACK:
			icon->frame(uvRectBySize(*icon->texture, 176, 80, 10, 10));
			break;
		case Icons::SCROLL_HOLDER:
			icon->frame(uvRectBySize(*icon->texture, 186, 80, 10, 10));
			break;
		case Icons::SEED_POUCH:
			icon->frame(uvRectBySize(*icon->texture, 196, 80, 10, 10));
			break;
		case Icons::WAND_HOLSTER:
			icon->frame(uvRectBySize(*icon->texture, 206, 80, 10, 10));
			break;
		case Icons::POTION_BANDOLIER:
			icon->frame(uvRectBySize(*icon->texture, 216, 80, 10, 10));
			break;
		case Icons::LIBGDX:
			icon->frame(uvRectBySize(*icon->texture, 0, 96, 16, 13));
			break;
		case Icons::ALEKS:
			icon->frame(uvRectBySize(*icon->texture, 16, 96, 16, 13));
			break;
		case Icons::WATA:
			icon->frame(uvRectBySize(*icon->texture, 0, 112, 17, 12));
			break;
		case Icons::PUMPKINVOLT:
			icon->frame(uvRectBySize(*icon->texture, 17, 112, 14, 15));
			break;
		case Icons::CELESTI:
			icon->frame(uvRectBySize(*icon->texture, 32, 96, 32, 32));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
		case Icons::LUMINE:
			icon->frame(uvRectBySize(*icon->texture, 64, 96, 32, 32));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
		case Icons::ARCNOR:
			icon->frame(uvRectBySize(*icon->texture, 96, 96, 32, 32));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
		case Icons::PURIGRO:
			icon->frame(uvRectBySize(*icon->texture, 128, 96, 32, 32));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
		case Icons::CUBE_CODE:
			icon->frame(uvRectBySize(*icon->texture, 160, 96, 27, 30));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
		case Icons::ALASTAIR:
			icon->frame(uvRectBySize(*icon->texture, 192, 96, 32, 32));
			icon->scale.set(scenes::PixelScene::align(0.49f));
			break;
	}
	return icon;
}

spd::Ref<Image> get(actors::hero::HeroClass cl) {
	switch (cl) {
		case actors::hero::HeroClass::WARRIOR:
			return spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::SEAL);
		case actors::hero::HeroClass::MAGE: {
			// The mage's staff has 2 extra top pixels for particles; chop them.
			spd::Ref<Image> result =
			    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::MAGES_STAFF);
			RectF frame = result->frame();
			frame.top += frame.height() / 8.0f;
			result->frame(frame);
			return result;
		}
		case actors::hero::HeroClass::ROGUE:
			return spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::ARTIFACT_CLOAK);
		case actors::hero::HeroClass::HUNTRESS:
			return spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::SPIRIT_BOW);
		case actors::hero::HeroClass::DUELIST:
			return spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::RAPIER);
		case actors::hero::HeroClass::CLERIC:
			return spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::ARTIFACT_TOME);
	}
	return nullptr;
}

spd::Ref<Image> get(levels::Level::Feeling feeling) {
	switch (feeling) {
		case levels::Level::Feeling::CHASM: return get(Icons::DEPTH_CHASM);
		case levels::Level::Feeling::WATER: return get(Icons::DEPTH_WATER);
		case levels::Level::Feeling::GRASS: return get(Icons::DEPTH_GRASS);
		case levels::Level::Feeling::DARK: return get(Icons::DEPTH_DARK);
		case levels::Level::Feeling::LARGE: return get(Icons::DEPTH_LARGE);
		case levels::Level::Feeling::TRAPS: return get(Icons::DEPTH_TRAPS);
		case levels::Level::Feeling::SECRETS: return get(Icons::DEPTH_SECRETS);
		case levels::Level::Feeling::NONE:
		default: return get(Icons::DEPTH);
	}
}

spd::Ref<Image> getLarge(levels::Level::Feeling feeling) {
	switch (feeling) {
		case levels::Level::Feeling::CHASM: return get(Icons::STAIRS_CHASM);
		case levels::Level::Feeling::WATER: return get(Icons::STAIRS_WATER);
		case levels::Level::Feeling::GRASS: return get(Icons::STAIRS_GRASS);
		case levels::Level::Feeling::DARK: return get(Icons::STAIRS_DARK);
		case levels::Level::Feeling::LARGE: return get(Icons::STAIRS_LARGE);
		case levels::Level::Feeling::TRAPS: return get(Icons::STAIRS_TRAPS);
		case levels::Level::Feeling::SECRETS: return get(Icons::STAIRS_SECRETS);
		case levels::Level::Feeling::NONE:
		default: return get(Icons::STAIRS);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
