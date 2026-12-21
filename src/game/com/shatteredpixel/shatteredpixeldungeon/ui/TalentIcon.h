// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentIcon
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   TalentIcon.java
//
// WHAT THIS IS: the 16x16 talent icon, one frame of the talent_icons sheet
// selected by a Talent's icon id (or a raw icon id).
//
// interfaces/talent_icons.png resolves through UiAtlas (Texture::get with a
// retry); without the HAL asset loader a 512x128 placeholder carries the real
// sheet's dimensions, so every TextureFilm frame is Java-exact (the same
// policy as BuffIcon and Icons).
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
enum class Talent : int32_t;
}  // namespace hero
}  // namespace actors

namespace ui {

class TalentIcon : public watabou::noosa::Image {
public:
	// Java: public TalentIcon( Talent talent )
	explicit TalentIcon(actors::hero::Talent talent);
	// Java: public TalentIcon( int icon )
	explicit TalentIcon(int icon);

private:
	// Java: private static final int SIZE = 16;
	static constexpr int SIZE = 16;
	// Java: private static TextureFilm film;
	inline static spd::Ref<watabou::noosa::TextureFilm> film_;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
