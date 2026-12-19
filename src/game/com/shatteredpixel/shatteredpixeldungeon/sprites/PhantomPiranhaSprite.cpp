// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.PhantomPiranhaSprite.
// See PhantomPiranhaSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PhantomPiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public PhantomPiranhaSprite() (:36-61)
PhantomPiranhaSprite::PhantomPiranhaSprite() {
	renderShadow = false;
	perspectiveRaise = 0.2f;

	// Java: texture( Assets.Sprites.PIRANHA );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::PIRANHA, 12, 16);

	const int c = 21;

	idle_ = headless::animation(8, true, frames, {c + 0, c + 1, c + 2, c + 1});

	run_ = headless::animation(20, true, frames, {c + 0, c + 1, c + 2, c + 1});

	attack_ = headless::animation(
	    20, false, frames,
	    {c + 3, c + 4, c + 5, c + 6, c + 7, c + 8, c + 9, c + 10, c + 11});

	die_ = headless::animation(4, false, frames, {c + 12, c + 13, c + 14});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:63-72)
void PhantomPiranhaSprite::link(Char& ch) {
	CharSprite::link(ch);
	renderShadow = false;

	if (sparkles == nullptr) {
		sparkles = emitter();
		// Java dereferences emitter() unconditionally; the port's pool can
		// return null when no scene is active, so it is guarded.
		if (sparkles != nullptr) {
			sparkles->pour(effects::Speck::factory(effects::Speck::LIGHT), 0.5f);
		}
	}
}

// Java: @Override public void update() (:74-81)
void PhantomPiranhaSprite::update() {
	MobSprite::update();

	if (sparkles != nullptr) {
		sparkles->visible = visible;
	}
}

// Java: @Override public void die() (:83-90)
void PhantomPiranhaSprite::die() {
	MobSprite::die();

	if (sparkles != nullptr) {
		sparkles->on = false;
	}
}

// Java: @Override public void kill() (:92-99)
void PhantomPiranhaSprite::kill() {
	MobSprite::kill();

	if (sparkles != nullptr) {
		sparkles->on = false;
	}
}

// Java: @Override public void onComplete( MovieClip.Animation anim )
// (:101-108)
void PhantomPiranhaSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (&anim == attack_.get()) {
		// Java: GameScene.ripple( ch.pos );
		if (ch == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "PhantomPiranhaSprite::onComplete(): ch is null (Java NPE'd "
			    "at ch.pos, PhantomPiranhaSprite.java:106)");
		}
		scenes::GameScene::ripple(ch->pos);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
