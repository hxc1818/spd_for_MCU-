// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RipperSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/RipperSprite.java (93 lines): the ripper demon's
// animation set, its alternating stab attack, its leap preparation and the
// leap animation played on top of a jump.
//
// PORTED: the constructor's animation table (stab/prep/leap included), the
// random `alt` seed, leapPrep(), jump()'s leap overlay, attack()'s alternating
// stab and onComplete()'s stab-to-attack remap.
// REPRESENTATION: texture( Assets.Sprites.RIPPER ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 15x14 frame size are exact and the UVs are the sheet's when it loads.
//   * jump(...)/attack(int) SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class RipperSprite : public MobSprite {
public:
	// Java: public RipperSprite() (:37-66).
	RipperSprite();

	// Java: public void leapPrep( int cell ) (:68-71).
	void leapPrep(int cell);

	// Java: @Override public void jump( int from, int to, float height,
	// float duration, Callback callback ) (:73-77). SHADOW.
	using CharSprite::jump;
	void jump(int from, int to, float height, float duration,
	          const spd::Ref<watabou::utils::Callback>& callback);

	// Java: @Override public void attack( int cell ) (:79-86). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:88-91).
	void onComplete(Animation& anim) override;

private:
	// Java: private Animation stab; (:31) / prep (:32) / leap (:33)
	spd::Ref<Animation> stab;
	spd::Ref<Animation> prep;
	spd::Ref<Animation> leap;

	// Java: private boolean alt = Random.Int(2) == 0; (:35). Initialised in
	// the constructor body (Random is not needed in the header).
	bool alt = false;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
