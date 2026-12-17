// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.AfterImageSprite.
// See AfterImageSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AfterImageSprite.h"

#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java: new AlphaTweener( this, 0, 3f ) { onComplete ->
// AfterImageSprite.this.killAndErase(); } (Feint.java:269-274).
class FadeTweener : public watabou::noosa::tweeners::AlphaTweener {
public:
	explicit FadeTweener(AfterImageSprite* sprite)
	    : AlphaTweener(sprite, 0, 3.0f), sprite_(sprite) {}

protected:
	void onComplete() override {
		// Java: AfterImageSprite.this.killAndErase();
		sprite_->killAndErase();
	}

private:
	AfterImageSprite* sprite_;
};

}  // namespace

// Java: @Override public void updateArmor() (:253-256)
void AfterImageSprite::updateArmor() {
	// Java: updateArmor( 6 ); //we can assume heroic armor
	MirrorSprite::updateArmor(6);
}

// Java: @Override public void resetColor() (:258-262)
void AfterImageSprite::resetColor() {
	// Java: super.resetColor();
	CharSprite::resetColor();
	// Java: alpha( 0.6f );
	alpha(0.6f);
}

// Java: @Override public void die() (:264-276)
void AfterImageSprite::die() {
	// Java: don't interrupt current animation to start fading;
	// this ensures the fake attack animation plays.
	if (parent != nullptr) {
		parent->add(spd::makeRef<FadeTweener>(this));
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
