// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM201Sprite.
// See DM201Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM201Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public DM201Sprite() (:30-50)
DM201Sprite::DM201Sprite() {
	// Java: texture( Assets.Sprites.DM200 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM200, 21, 18);

	const int c = 12;

	idle_ = headless::animation(2, true, frames, {c + 0, c + 1});

	run_ = headless::clone(idle_);

	attack_ = headless::animation(15, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::animation(15, false, frames, {c + 7, c + 8, c + 8, c + 7});

	die_ = headless::animation(8, false, frames, {c + 9, c + 10, c + 11});

	play(idle_);
}

// Java: @Override public void place(int cell) (:52-57)
void DM201Sprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void die() (:59-63)
void DM201Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 8 );
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 8);
	}
	MobSprite::die();
}

namespace {

// Java's anonymous Callback in zap(): Sample GAS then
// ((DM201)ch).onZapComplete().
class DM201ZapCallback : public watabou::utils::Callback {
public:
	explicit DM201ZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		// Java: Sample.INSTANCE.play( Assets.Sounds.GAS );
		watabou::noosa::Sample::instance().play(Assets::Sounds::GAS);

		if (ch_ == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "DM201Sprite zap callback: ch is null");
		}
		if (std::strcmp(ch_->javaClassName(),
		                "com.shatteredpixel.shatteredpixeldungeon.actors."
		                "mobs.DM201") != 0) {
			spd::throwJavaException(
			    "ClassCastException",
			    "DM201Sprite zap callback: \"%s\" is not a DM201 (Java's "
			    "cast would throw)",
			    ch_->javaClassName());
		}
		static_cast<mobs::DM201*>(ch_)->onZapComplete();
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public void zap(int cell) (:65-83)
void DM201Sprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar( parent, MagicMissile.CORROSION, this,
	//       cell, callback );
	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "DM201Sprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, DM201Sprite.java:78)");
	}
	effects::MagicMissile::boltFromChar(
	    *parent, effects::MagicMissile::CORROSION, this, cell,
	    spd::makeRef<DM201ZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.MISS, 1f, 1.5f );
	watabou::noosa::Sample::instance().play(Assets::Sounds::MISS, 1.0f, 1.5f);
	// Java: GLog.w( Messages.get( DM201.class, "vent" ) ).
	// The mob's MessageClass is not exposed from actors/mobs, so the binary
	// name is spelled here (the class itself is ported).
	static const messages::MessageClass kDM201Class{
	    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201", nullptr};
	utils::GLog::w(messages::Messages::get(&kDM201Class, "vent"));
}

// Java: @Override public void onComplete(Animation anim) (:85-92)
void DM201Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:94-97)
int DM201Sprite::blood() {
	return 0xFFFFFF88;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
