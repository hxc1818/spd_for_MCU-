// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WandmakerSprite.
// See WandmakerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WandmakerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public WandmakerSprite() (:37-48)
WandmakerSprite::WandmakerSprite() {
	// Java: texture( Assets.Sprites.MAKER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::MAKER, 12, 14);

	idle_ = headless::animation(
	    10, true, frames,
	    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 2,
	     1});

	run_ = headless::animation(20, true, frames, {0});

	die_ = headless::animation(20, false, frames, {0});

	play(idle_);
}

// Java: @Override public void link( Char ch ) (:51-55)
void WandmakerSprite::link(Char& ch) {
	CharSprite::link(ch);
	add(State::SHIELDED);
}

// Java: @Override public void die() (:57-68)
void WandmakerSprite::die() {
	MobSprite::die();

	processStateRemoval(State::SHIELDED);
	// Java: emitter().start( ElmoParticle.FACTORY, 0.03f, 60 );
	// The emitter pool is absent without a live GameScene, so the flame is
	// guarded (Java would NPE there).
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->start(effects::particles::ElmoParticle::FACTORY, 0.03f, 60);
	}

	// Java: if (visible) Sample.INSTANCE.play( Assets.Sounds.BURNING );
	if (visible) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
