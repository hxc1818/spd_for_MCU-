// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BlacksmithSprite.
// See BlacksmithSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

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

	// Java: emitter = new Emitter(); emitter.autoKill = false;
	//       emitter.pos( x + 7, y + 12 ); parent.add( emitter );
	emitter_ = spd::makeRef<watabou::noosa::particles::Emitter>();
	emitter_->autoKill = false;
	emitter_->pos(x + 7, y + 12);
	if (parent != nullptr) {
		parent->add(emitter_);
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
		emitter_->burst(effects::Speck::factory(effects::Speck::FORGE), 3);
		// Java: if (!Music.INSTANCE.paused()) {
		//           float volume = 0.2f / (Dungeon.level.distance(ch.pos,
		//                                     Dungeon.hero.pos));
		//           Sample.INSTANCE.play(Assets.Sounds.EVOKE, volume, volume,
		//                                0.8f);
		//       }
		if (!watabou::noosa::Music::instance().paused()) {
			if (Dungeon::level == nullptr || Dungeon::hero == nullptr ||
			    ch == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "BlacksmithSprite::onComplete(): level/hero/ch is null "
				    "(Java NPE'd at Dungeon.level.distance, "
				    "BlacksmithSprite.java:82)");
			}
			const float volume =
			    0.2f / static_cast<float>(
			               Dungeon::level->distance(ch->pos, Dungeon::hero->pos));
			// Java: play( EVOKE, volume, volume, 0.8f ) -- left/right volume
			// and pitch; the port's play( asset, volume, pitch ) keeps the
			// mono volume and the pitch.
			watabou::noosa::Sample::instance().play(Assets::Sounds::EVOKE,
			                                       volume, 0.8f);
		}
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
