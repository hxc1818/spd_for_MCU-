// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BlacksmithSprite.
// See BlacksmithSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public BlacksmithSprite() (:32-51)
BlacksmithSprite::BlacksmithSprite() {
	// Java: texture( Assets.Sprites.TROLL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::TROLL, 13, 16);

	idle_ = headless::animation(15, true, frames,
	                            {0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 3});

	run_ = headless::animation(20, true, frames, {0});

	die_ = headless::animation(20, false, frames, {0});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:53-62)
void BlacksmithSprite::link(Char& ch) {
	CharSprite::link(ch);

	emitter_ = CharSprite::emitter();
	if (emitter_ != nullptr) {
		emitter_->autoKill = false;
		emitter_->pos(x + 7, y + 12);
		// Java: parent.add(emitter); -- needs a Ref<Gizmo>, see the header.
	}
}

// Java: @Override public void update() (:64-72)
void BlacksmithSprite::update() {
	MobSprite::update();
	if (emitter_ != nullptr) {
		emitter_->visible = visible;
	}
}

// Java: @Override public void onComplete(Animation anim) (:74-83)
void BlacksmithSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (visible && emitter_ != nullptr && &anim == idle_.get()) {
		// Java: emitter.burst( Speck.factory( Speck.FORGE ), 3 );
		//       if (!Music.INSTANCE.paused()) {
		//         float volume = 0.2f / (Dungeon.level.distance(ch.pos,
		//                                   Dungeon.hero.pos));
		//         Sample.INSTANCE.play(Assets.Sounds.EVOKE, volume, volume,
		//                               0.8f);
		//       }
		// Speck, Music and Sample are unported.
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
