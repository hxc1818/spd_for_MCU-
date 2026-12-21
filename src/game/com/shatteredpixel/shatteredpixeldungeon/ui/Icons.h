// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.ui.Icons
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.java
//
// WHAT THIS IS: the icon registry. Every interface icon is a frame of
// interfaces/icons.png, looked up by enum constant; get(HeroClass) and
// get(Level.Feeling) build item/depth icons from the same atlas data.
//
// PORTED: the complete enum (:27-175), every uvRectBySize frame in
// get(Icons) with its 0.49f scale-down for the large about-screen logos,
// the DISPLAY -> DISPLAY_PORT/DISPLAY_LAND branch, the run-type offsets
// (:500-511), and the HeroClass/Feeling overloads.
//
// REPRESENTATION DECISIONS:
//   * Assets.Interfaces.ICONS resolves through UiAtlas (Texture::get with a
//     retry). Without the HAL asset loader a cached 256x128 placeholder stands
//     in; the real icons.png is exactly 256x128, so every normalised UV rect is
//     Java-exact either way.
//   * Java's enum method get() becomes the free function get(Icons); the
//     enum itself is a scoped enum plus free functions (same decision as
//     HeroClass).
//   * ItemSprite lives in sprites/ (shatteredpixeldungeon::sprites); the
//     HeroClass overload returns the same item icons.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public enum Icons (:27-175) -- same constants, same order.
enum class Icons {
	ENTER,
	GOLD,
	RANKINGS,
	BADGES,
	NEWS,
	CHANGES,
	PREFS,
	SHPX,
	JOURNAL,
	EXIT,
	DISPLAY,
	DISPLAY_LAND,
	DISPLAY_PORT,
	DATA,
	AUDIO,
	LANGS,
	CONTROLLER,
	KEYBOARD,
	STATS,
	CHALLENGE_GREY,
	SCROLL_GREY,
	SEED,
	LEFTARROW,
	RIGHTARROW,
	CALENDAR,
	CHEVRON,
	SHUFFLE,
	TARGET,
	INFO,
	WARNING,
	UNCHECKED,
	CHECKED,
	CLOSE,
	PLUS,
	REPEAT,
	ARROW,
	CHALLENGE_COLOR,
	SCROLL_COLOR,
	COPY,
	PASTE,
	BACKPACK_LRG,
	TALENT,
	MAGNIFY,
	SNAKE,
	BUFFS,
	CATALOG,
	ALCHEMY,
	GRASS,
	STAIRS,
	STAIRS_CHASM,
	STAIRS_WATER,
	STAIRS_GRASS,
	STAIRS_DARK,
	STAIRS_LARGE,
	STAIRS_TRAPS,
	STAIRS_SECRETS,
	WELL_HEALTH,
	WELL_AWARENESS,
	SACRIFICE_ALTAR,
	DISTANT_WELL,
	SKULL,
	BUSY,
	COMPASS,
	SLEEP,
	ALERT,
	LOST,
	INVESTIGATE,
	DEPTH,
	DEPTH_CHASM,
	DEPTH_WATER,
	DEPTH_GRASS,
	DEPTH_DARK,
	DEPTH_LARGE,
	DEPTH_TRAPS,
	DEPTH_SECRETS,
	CHAL_COUNT,
	COIN_SML,
	ENERGY_SML,
	BACKPACK,
	SEED_POUCH,
	SCROLL_HOLDER,
	WAND_HOLSTER,
	POTION_BANDOLIER,
	LIBGDX,
	ALEKS,
	WATA,
	PUMPKINVOLT,
	CELESTI,
	LUMINE,
	CUBE_CODE,
	PURIGRO,
	ARCNOR,
	ALASTAIR
};

// Java: public Image get() (:177-179) / public static Image get( Icons type )
// (:181-495).
spd::Ref<watabou::noosa::Image> get(Icons type);

// Java: public static Image get( HeroClass cl ) (:513-530).
spd::Ref<watabou::noosa::Image> get(actors::hero::HeroClass cl);

// Java: public static Image get( Level.Feeling feeling ) (:532-549).
spd::Ref<watabou::noosa::Image> get(levels::Level::Feeling feeling);

// Java: public static Image getLarge( Level.Feeling feeling ) (:551-568).
spd::Ref<watabou::noosa::Image> getLarge(levels::Level::Feeling feeling);

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
