// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentIcon.
// See TalentIcon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.TALENT_ICONS ). UiAtlas resolves
// the real 512x128 sheet whenever it is available and keeps a neutral grey
// stand-in of the same size for headless runs.
const spd::Ref<Texture>& talentIconsAtlas() {
	return uiAtlas(Assets::Interfaces::TALENT_ICONS);
}

}  // namespace

// Java: public TalentIcon( Talent talent ) { this(talent.icon()); }
TalentIcon::TalentIcon(actors::hero::Talent talent)
    : TalentIcon(actors::hero::talentIcon(talent)) {}

// Java: public TalentIcon( int icon )
TalentIcon::TalentIcon(int icon) : watabou::noosa::Image(talentIconsAtlas()) {
	// Java: if (film == null) film = new TextureFilm(texture, SIZE, SIZE);
	if (!film_) {
		film_ = spd::makeRef<watabou::noosa::TextureFilm>(texture, SIZE, SIZE);
	}

	// Java: frame( film.get( icon ) );
	const watabou::utils::RectF* frameRect = film_->get(icon);
	SPD_ASSERT(frameRect != nullptr, "TalentIcon: no such icon frame");
	if (frameRect != nullptr) {
		frame(*frameRect);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
