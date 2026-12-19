// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GuardSprite.
// See GuardSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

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

// Java: public GuardSprite() (:28-43)
GuardSprite::GuardSprite() {
	// Java: texture( Assets.Sprites.GUARD );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GUARD, 12, 16);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(15, true, frames, {2, 3, 4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {8, 9, 10});

	die_ = headless::animation(8, false, frames, {11, 12, 13, 14});

	play(idle_);
}

// Java: @Override public void play(Animation anim) (:45-50)
void GuardSprite::play(const spd::Ref<Animation>& anim) {
	if (anim == die_) {
		// Java: emitter().burst( ShadowParticle.UP, 4 );
		watabou::noosa::particles::Emitter* const emitter = this->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::particles::ShadowParticle::UP, 4);
		}
	}
	CharSprite::play(anim);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
