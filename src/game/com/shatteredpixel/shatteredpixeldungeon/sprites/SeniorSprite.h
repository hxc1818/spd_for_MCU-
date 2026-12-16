// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SeniorSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/SeniorSprite.java (69 lines): the senior monk's
// animation set (frame offset 17 of the monk sheet), its random kick variant
// and the kick-to-attack completion remap.
//
// PORTED: the constructor's animation table (including the private kick
// animation), attack()'s 30% kick and onComplete()'s kick remap.
// REPRESENTATION: texture( Assets.Sprites.MONK ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 15x14 frame size are exact and the UVs are the sheet's when it loads.
//   * attack(int) SHADOWS CharSprite::attack (non-virtual here).
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SeniorSprite : public MobSprite {
public:
	// Java: public SeniorSprite() (:32-55).
	SeniorSprite();

	// Java: @Override public void attack( int cell ) (:57-63). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:65-68).
	void onComplete(Animation& anim) override;

private:
	// Java: private Animation kick; (:30)
	spd::Ref<Animation> kick;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
