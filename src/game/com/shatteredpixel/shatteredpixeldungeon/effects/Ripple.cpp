// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Ripple.
// See Ripple.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Ripple.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using levels::Level;
using tiles::DungeonTilemap;
using watabou::noosa::Game;

// Java: public Ripple() (:31-33) -- super( Effects.get( RIPPLE ) ) is
// Image(Image), the copy constructor.
Ripple::Ripple()
    : watabou::noosa::Image(*Effects::get(Effects::Type::RIPPLE)) {}

// Port-only: a recycled Ripple kept the effects sheet it was built with.
// Effects.get() is late-loading; re-copy the constructor's texture and frame
// on every reset so a sheet installed later wins. A still-missing sheet
// leaves the current state alone.
void Ripple::refreshTexture() {
	const spd::Ref<watabou::noosa::Image> src =
	    Effects::get(Effects::Type::RIPPLE);
	if (src->texture == nullptr) {
		return;
	}
	texture = src->texture;
	frame(src->frame());
}

// Java: public void reset( int p ) (:35-50)
void Ripple::reset(int p) {
	revive();
	refreshTexture();

	// Java: Dungeon.level.width() -- the Level is required; a null level is a
	// wiring bug (Java would NPE here too).
	SPD_ASSERT(Dungeon::level != nullptr, "Ripple::reset: no Dungeon.level");
	if (Dungeon::level == nullptr) {
		return;
	}

	x = static_cast<float>(p % Dungeon::level->width()) * DungeonTilemap::SIZE;
	y = static_cast<float>(p / Dungeon::level->width()) * DungeonTilemap::SIZE;

	origin.set(width / 2, height / 2);
	scale.set(0);

	time = TIME_TO_FADE;
}

// Java: @Override public void update() (:52-65)
void Ripple::update() {
	Image::update();

	if ((time -= Game::elapsed) <= 0) {
		kill();
	} else {
		float p = time / TIME_TO_FADE;
		scale.set(1 - p);
		alpha(p);
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
