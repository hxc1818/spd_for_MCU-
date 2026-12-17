// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.HeroIcon.
// See HeroIcon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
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

// Java: TextureCache.get( Assets.Interfaces.HERO_ICONS ). 128x256; the grey
// placeholder of the same size is the headless fallback.
const spd::Ref<Texture>& heroIconsAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::HERO_ICONS);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(128, 256, 0xFF808080u));
	return fallback;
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

// Java: public HeroIcon( HeroSubClass subCls )
HeroIcon::HeroIcon(actors::hero::HeroSubClass subCls)
    : HeroIcon(actors::hero::heroSubClassIcon(subCls)) {}

// Java: public HeroIcon( ActionIndicator.Action action )
HeroIcon::HeroIcon(ActionIndicator::Action& action)
    : HeroIcon(action.actionIcon()) {}

// Java: public HeroIcon( ClericSpell spell )
HeroIcon::HeroIcon(actors::hero::spells::ClericSpell& spell)
    : HeroIcon(spell.icon()) {}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
