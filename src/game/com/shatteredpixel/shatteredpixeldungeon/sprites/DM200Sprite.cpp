// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM200Sprite.
// See DM200Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM200Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"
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

// Java: public DM200Sprite() (:30-53)
DM200Sprite::DM200Sprite() : DM200Sprite(0) {}

// C++ stand-in for Java's constructor calling the virtual texOffset().
DM200Sprite::DM200Sprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.DM200 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM200, 21, 18);

	idle_ = headless::animation(10, true, frames, {c + 0, c + 1});

	run_ = headless::animation(10, true, frames, {c + 2, c + 3});

	attack_ = headless::animation(15, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::animation(15, false, frames, {c + 7, c + 8, c + 8, c + 7});

	die_ = headless::animation(8, false, frames, {c + 9, c + 10, c + 11});

	play(idle_);
}

// Java: protected int texOffset() (:55-57)
int DM200Sprite::texOffset() {
	return 0;
}

namespace {

// The dotted JVM names of DM200 and its DM201 subclass (Java's cast accepts
// both; DM201 shadows onZapComplete, which its own sprite calls).
const char* const kDM200Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200";
const char* const kDM201Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201";

// Java's anonymous Callback in zap(): ((DM200)ch).onZapComplete().
class DM200ZapCallback : public watabou::utils::Callback {
public:
	explicit DM200ZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		if (ch_ == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "DM200Sprite zap callback: ch is null");
		}
		const char* const name = ch_->javaClassName();
		if (std::strcmp(name, kDM200Name) != 0 &&
		    std::strcmp(name, kDM201Name) != 0) {
			spd::throwJavaException(
			    "ClassCastException",
			    "DM200Sprite zap callback: \"%s\" is not a DM200 (Java's "
			    "cast would throw)",
			    name);
		}
		// Java's virtual dispatch: DM201 shadows onZapComplete, so a DM201
		// (a DM200 subclass) must reach its own body.
		if (std::strcmp(name, kDM201Name) == 0) {
			static_cast<mobs::DM201*>(ch_)->onZapComplete();
		} else {
			static_cast<mobs::DM200*>(ch_)->onZapComplete();
		}
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public void zap(int cell) (:62-78)
void DM200Sprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar( parent, MagicMissile.SPECK +
	//       Speck.TOXIC, this, cell, callback { ((DM200) ch).onZapComplete(); }
	//       );
	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "DM200Sprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, DM200Sprite.java:71)");
	}
	effects::MagicMissile::boltFromChar(
	    *parent, effects::MagicMissile::SPECK + effects::Speck::TOXIC, this,
	    cell, spd::makeRef<DM200ZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.GAS );
	watabou::noosa::Sample::instance().play(Assets::Sounds::GAS);
	// Java: GLog.w( Messages.get( DM200.class, "vent" ) ).
	// The mob's MessageClass is not exposed from actors/mobs, so the binary
	// name is spelled here (the class itself is ported).
	static const messages::MessageClass kDM200Class{
	    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200", nullptr};
	utils::GLog::w(messages::Messages::get(&kDM200Class, "vent"));
}

// Java: @Override public void place(int cell) (:80-85)
void DM200Sprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void die() (:87-91)
void DM200Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 8 );
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 8);
	}
	MobSprite::die();
}

// Java: @Override public void onComplete(Animation anim) (:93-100)
void DM200Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:102-105)
int DM200Sprite::blood() {
	return 0xFFFFFF88;
}

// Java: public static class Vault extends DM200Sprite (:107-114)
DM200Sprite::Vault::Vault() : DM200Sprite(24) {}

int DM200Sprite::Vault::texOffset() {
	return 24;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
