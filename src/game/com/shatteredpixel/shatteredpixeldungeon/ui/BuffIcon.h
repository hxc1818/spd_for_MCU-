// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIcon
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BuffIcon.java
//
// WHAT THIS IS: one frame of the buff icon sheet, either the 7x7 small sheet
// or the 16x16 large one, selected by a BuffIndicator icon id. refresh(Buff)
// also applies the buff's tint, so the same visual carries positive/negative
// colouring.
//
// The buffs.png / large_buffs.png atlases resolve through UiAtlas (Texture::get
// with a retry); when the HAL asset loader is absent (headless) a grey
// placeholder with the REAL dimensions (128x64 and 256x128) keeps every
// TextureFilm frame rectangle Java-exact. refresh() re-samples the atlas, so a
// BuffIcon built before a late asset install adopts the real sheet instead of
// keeping the stand-in forever.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BuffIcon : public watabou::noosa::Image {
public:
	// Java: private static final int SML_SIZE = 7; / LRG_SIZE = 16;
	static constexpr int SML_SIZE = 7;
	static constexpr int LRG_SIZE = 16;

	// Java: public BuffIcon( Buff buff, boolean large )
	BuffIcon(actors::buffs::Buff& buff, bool large);
	// Java: public BuffIcon( int icon, boolean large )
	BuffIcon(int icon, bool large);

	// Java: public void refresh( Buff buff )
	void refresh(actors::buffs::Buff& buff);
	// Java: public void refresh( int icon )
	void refresh(int icon);

	bool large() const { return large_; }

private:
	// Java: private final boolean large;
	bool large_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
