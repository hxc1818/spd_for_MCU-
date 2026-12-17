// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PylonSprite.
// See PylonSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PylonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BlastParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Pylon::javaClassName() returns this literal (Pylon.cpp kName).
constexpr const char* kPylonName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";

// Java: ch instanceof Pylon. Null (and any other Char) gives null.
mobs::Pylon* asPylon(Char* ch) {
	if (ch == nullptr || std::strcmp(ch->javaClassName(), kPylonName) != 0) {
		return nullptr;
	}
	return static_cast<mobs::Pylon*>(ch);
}

}  // namespace

// Java: public PylonSprite() (:35-59)
PylonSprite::PylonSprite() {
	perspectiveRaise = 5 / 16.0f;  // 1 pixel less
	renderShadow = false;

	// Java: texture( Assets.Sprites.PYLON );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::PYLON, 10, 20);

	idle_ = headless::animation(1, false, frames, {0});

	activeIdle = headless::animation(1, false, frames, {1});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	die_ = headless::animation(1, false, frames, {2});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:61-68)
void PylonSprite::link(Char& ch) {
	CharSprite::link(ch);
	mobs::Pylon* const pylon = asPylon(&ch);
	if (pylon != nullptr && ch.alignment == Char::Alignment::ENEMY) {
		activate();
	}
	renderShadow = false;
}

// Java: @Override public void place(int cell) (:70-74)
void PylonSprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: public void activate() (:76-79)
void PylonSprite::activate() {
	idle_ = headless::clone(activeIdle);
	idle();
}

// Java: @Override public void play(Animation anim) (:81-89)
void PylonSprite::play(const spd::Ref<Animation>& anim) {
	if (anim == die_) {
		if (ch == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "PylonSprite::play(): ch is null (Java NPE'd at ch.pos, "
			    "PylonSprite.java:84)");
		}
		// Java: turnTo(ch.pos, ch.pos+1); -- always face right to merge with
		// custom tiles.
		turnTo(ch->pos, ch->pos + 1);
		watabou::noosa::particles::Emitter* const emitterPtr = emitter();
		if (emitterPtr != nullptr) {
			emitterPtr->burst(effects::particles::BlastParticle::FACTORY, 20);
		}
		// Java: Sample.INSTANCE.play( Assets.Sounds.BLAST );
		watabou::noosa::Sample::instance().play(Assets::Sounds::BLAST);
	}
	CharSprite::play(anim);
}

// Java: @Override public void onComplete(Animation anim) (:91-97)
void PylonSprite::onComplete(Animation& anim) {
	if (&anim == attack_.get()) {
		flash();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:99-102)
int PylonSprite::blood() {
	return 0xFFFFFF88;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
