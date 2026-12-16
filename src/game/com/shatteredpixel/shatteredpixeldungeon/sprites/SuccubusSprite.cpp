// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SuccubusSprite.
// See SuccubusSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SuccubusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public SuccubusSprite() (:31-44)
SuccubusSprite::SuccubusSprite() {
	// Java: texture( Assets.Sprites.SUCCUBUS );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SUCCUBUS, 12, 15);

	idle_ = headless::animation(
	    8, true, frames,
	    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1});

	run_ = headless::animation(15, true, frames, {3, 4, 5, 6, 7, 8});

	attack_ = headless::animation(12, false, frames, {9, 10, 11});

	die_ = headless::animation(10, false, frames, {12});

	play(idle_);
}

// Java: @Override public void die() (:46-51)
void SuccubusSprite::die() {
	MobSprite::die();
	// Java: emitter().burst( Speck.factory( Speck.HEART ), 6 );
	//       emitter().burst( ShadowParticle.UP, 8 );
	// The emitter pool is unported (emitter() is null headless), so the
	// hearts and shadow wisps are not spawned.
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::HEART), 6);
		emitter->burst(effects::particles::ShadowParticle::UP, 8);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
