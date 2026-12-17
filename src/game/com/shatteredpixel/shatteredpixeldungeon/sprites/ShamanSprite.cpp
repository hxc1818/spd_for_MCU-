// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ShamanSprite.
// See ShamanSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShamanSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Shaman.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Group.h"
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

// The concrete Shaman JVM class names. Red/Blue/Purple are ported;
// VaultShaman is not, but no instance of it can exist before it is.
constexpr const char* kRedShamanName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$RedShaman";
constexpr const char* kBlueShamanName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$BlueShaman";
constexpr const char* kPurpleShamanName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$"
    "PurpleShaman";
constexpr const char* kVaultShamanName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
    "VaultShaman";

// Java's unchecked `(Shaman) ch`: null NPEs, a non-Shaman throws
// ClassCastException.
mobs::Shaman* asShaman(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	const char* const name = ch->javaClassName();
	if (std::strcmp(name, kRedShamanName) != 0 &&
	    std::strcmp(name, kBlueShamanName) != 0 &&
	    std::strcmp(name, kPurpleShamanName) != 0 &&
	    std::strcmp(name, kVaultShamanName) != 0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a Shaman (Java's (Shaman) cast would throw)",
		    where, name);
	}
	return static_cast<mobs::Shaman*>(ch);
}

// The Java anonymous Callback in zap(): ((Shaman)ch).onZapComplete(). It reads
// the sprite's ch field at call time, like an inner class.
class ZapCompleteCallback : public watabou::utils::Callback {
public:
	explicit ZapCompleteCallback(ShamanSprite* sprite) : sprite_(sprite) {}

	void call() override {
		asShaman(sprite_->ch, "ShamanSprite::zap(callback)")->onZapComplete();
	}

private:
	ShamanSprite* sprite_;
};

}  // namespace

// Java: public ShamanSprite() (:37-61). C++ stand-in for the texOffset()
// virtual call in the Java constructor.
ShamanSprite::ShamanSprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.SHAMAN );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SHAMAN, 12, 15);

	idle_ = headless::animation(
	    2, true, frames,
	    {c + 0, c + 0, c + 0, c + 1, c + 0, c + 0, c + 1, c + 1});

	run_ = headless::animation(12, true, frames, {c + 4, c + 5, c + 6, c + 7});

	attack_ = headless::animation(12, false, frames, {c + 2, c + 3, c + 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {c + 8, c + 9, c + 10});

	play(idle_);
}

// Java: public void zap( int cell ) (:63-78)
void ShamanSprite::zap(int cell) {
	CharSprite::zap(cell);

	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "ShamanSprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, ShamanSprite.java:67)");
	}
	const spd::Ref<watabou::utils::Callback> callback =
	    spd::makeRef<ZapCompleteCallback>(this);
	effects::MagicMissile::boltFromChar(*parent, boltType, this, cell,
	                                    callback);

	// Java: Sample.INSTANCE.play( Assets.Sounds.ZAP );
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
}

// Java: @Override public void onComplete( Animation anim ) (:80-86)
void ShamanSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: public static class Red (:88-97). Instance initializer
// boltType = MagicMissile.SHAMAN_RED.
ShamanSprite::Red::Red() : ShamanSprite(0) {
	boltType = effects::MagicMissile::SHAMAN_RED;
}

int ShamanSprite::Red::texOffset() {
	return 0;
}

// Java: public static class Blue (:99-108). boltType = SHAMAN_BLUE.
ShamanSprite::Blue::Blue() : ShamanSprite(21) {
	boltType = effects::MagicMissile::SHAMAN_BLUE;
}

int ShamanSprite::Blue::texOffset() {
	return 21;
}

// Java: public static class Purple (:110-119). boltType = SHAMAN_PURPLE.
ShamanSprite::Purple::Purple() : ShamanSprite(42) {
	boltType = effects::MagicMissile::SHAMAN_PURPLE;
}

int ShamanSprite::Purple::texOffset() {
	return 42;
}

// Java: public static class Vault (:121-130). boltType = SHAMAN_ELMO.
ShamanSprite::Vault::Vault() : ShamanSprite(63) {
	boltType = effects::MagicMissile::SHAMAN_ELMO;
}

int ShamanSprite::Vault::texOffset() {
	return 63;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
