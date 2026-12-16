// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.HeroIcon.
// See HeroIcon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

// interfaces/hero_icons.png is 128x256 in the Java assets; the pixels are a
// neutral grey placeholder until a PNG decoder lands.
const spd::Ref<Texture>& heroIconsAtlas() {
	static spd::Ref<Texture> atlas;
	if (atlas == nullptr) {
		atlas = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(128, 256, 0xFF808080u));
	}
	return atlas;
}

}  // namespace

watabou::noosa::TextureFilm& HeroIcon::film() {
	static watabou::noosa::TextureFilm value(heroIconsAtlas(), SIZE, SIZE);
	return value;
}

// Port-only shared core of the four Java constructors.
HeroIcon::HeroIcon(int icon) : watabou::noosa::Image(heroIconsAtlas()) {
	const watabou::utils::RectF* frame = film().get(icon);
	SPD_ASSERT(frame != nullptr, "HeroIcon: no frame for icon");
	if (frame != nullptr) this->frame(*frame);
}

// Java: public HeroIcon( ArmorAbility abil )
HeroIcon::HeroIcon(actors::hero::abilities::ArmorAbility& abil)
    : HeroIcon(abil.icon()) {}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
