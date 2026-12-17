// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GhostSprite.
// See GhostSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GhostSprite() (:28-49)
GhostSprite::GhostSprite() {
	// Java: texture( Assets.Sprites.GHOST );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GHOST, 14, 15);

	idle_ = headless::animation(5, true, frames, {0, 1});

	run_ = headless::animation(10, true, frames, {0, 1});

	attack_ = headless::animation(10, false, frames, {0, 2, 3});

	die_ = headless::animation(8, false, frames, {0, 4, 5, 6, 7});

	play(idle_);
}

// Java: @Override public void draw() (:51-55)
void GhostSprite::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	MobSprite::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: @Override public void die() (:57-61)
void GhostSprite::die() {
	MobSprite::die();
	// Java: emitter().start( ShaftParticle.FACTORY, 0.3f, 4 );
	//       emitter().start( Speck.factory( Speck.LIGHT ), 0.2f, 3 );
	watabou::noosa::particles::Emitter* const shaftEmitter = emitter();
	if (shaftEmitter != nullptr) {
		shaftEmitter->start(effects::particles::ShaftParticle::FACTORY, 0.3f, 4);
	}
	watabou::noosa::particles::Emitter* const lightEmitter = emitter();
	if (lightEmitter != nullptr) {
		lightEmitter->start(effects::Speck::factory(effects::Speck::LIGHT), 0.2f,
		                    3);
	}
}

// Java: @Override public int blood() (:63-66)
int GhostSprite::blood() {
	return 0xFFFFFF;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
