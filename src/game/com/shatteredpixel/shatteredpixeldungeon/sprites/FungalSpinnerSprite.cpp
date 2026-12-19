// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSpinnerSprite.
// See FungalSpinnerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalSpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java's `(Spinner) ch`: a null char NPEs, a non-Spinner casts.
mobs::Spinner* asSpinner(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	if (std::strcmp(
	        ch->javaClassName(),
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner") !=
	    0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a Spinner (Java's cast would throw)", where,
		    ch->javaClassName());
	}
	return static_cast<mobs::Spinner*>(ch);
}

// Java's anonymous Callback in zap(): ((Spinner)ch).shootWeb().
class SpinnerZapCallback : public watabou::utils::Callback {
public:
	explicit SpinnerZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		asSpinner(ch_, "FungalSpinnerSprite zap callback")->shootWeb();
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public FungalSpinnerSprite() (:26-47)
FungalSpinnerSprite::FungalSpinnerSprite() {
	perspectiveRaise = 0.0f;

	// Java: texture( Assets.Sprites.FUNGAL_SPINNER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::FUNGAL_SPINNER, 16, 16);

	idle_ = headless::animation(10, true, frames, {0, 0, 0, 0, 0, 1, 0, 1});

	run_ = headless::animation(15, true, frames, {0, 2, 0, 3});

	attack_ = headless::animation(12, false, frames, {0, 4, 5, 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {6, 7, 8, 9});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:49-59)
void FungalSpinnerSprite::link(Char& ch) {
	MobSprite::link(ch);
	if (parent != nullptr) {
		parent->sendToBack(this);
		// Java: if (aura != null) parent.sendToBack(aura);
		if (aura_ != nullptr) {
			parent->sendToBack(aura_.get());
		}
	}
	renderShadow = false;
}

// Java: public void zap(int cell) (:61-75)
void FungalSpinnerSprite::zap(int cell) {
	CharSprite::zap(cell);
	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "FungalSpinnerSprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, FungalSpinnerSprite.java:77)");
	}
	// Java: MagicMissile.boltFromChar(parent, MagicMissile.FOLIAGE, this,
	//       cell, callback { ((Spinner)ch).shootWeb(); });
	effects::MagicMissile::boltFromChar(
	    *parent, effects::MagicMissile::FOLIAGE, this, cell,
	    spd::makeRef<SpinnerZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.MISS );
	watabou::noosa::Sample::instance().play(Assets::Sounds::MISS);
}

// Java: @Override public void onComplete(MovieClip.Animation anim) (:77-82)
void FungalSpinnerSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		play(run_);
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:84-87)
int FungalSpinnerSprite::blood() {
	return 0xFF88CC44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
