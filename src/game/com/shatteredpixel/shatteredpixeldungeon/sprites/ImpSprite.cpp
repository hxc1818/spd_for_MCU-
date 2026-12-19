// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ImpSprite.
// See ImpSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public ImpSprite() (:28-47)
ImpSprite::ImpSprite() {
	// Java: texture( Assets.Sprites.IMP );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::IMP, 12, 14);

	idle_ = headless::animation(
	    10, true, frames,
	    {0, 1, 2, 3, 0, 1, 2, 3, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
	     0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 3, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4,
	     0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4});

	run_ = headless::animation(20, true, frames, {0});

	die_ = headless::animation(10, false, frames, {0});

	play(idle_);
}

// Java: @Override public void onComplete(Animation anim) (:49-58)
void ImpSprite::onComplete(Animation& anim) {
	if (&anim == die_.get()) {
		// Java: emitter().burst( Speck.factory( Speck.WOOL ), 15 );
		watabou::noosa::particles::Emitter* const emitter = this->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 15);
		}
		killAndErase();
	} else {
		MobSprite::onComplete(anim);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
