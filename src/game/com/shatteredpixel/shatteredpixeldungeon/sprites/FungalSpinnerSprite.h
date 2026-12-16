// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSpinnerSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/FungalSpinnerSprite.java (83 lines): the fungal
// spinner's animation set, its back-of-the-wall link and the web-zap
// completion.
//
// PORTED: the constructor's animation table (perspectiveRaise = 0 included),
// link()'s sendToBack and renderShadow=false, onComplete()'s zap branch and
// blood().
// REPRESENTATION: texture( Assets.Sprites.FUNGAL_SPINNER ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
// MagicMissile and Sample are unported, and CharSprite has no `aura` field, so
// zap() only runs the animation half: the foliage bolt, its sound and
// Spinner.shootWeb() callback have no counterpart here.
// UNPORTED DEPENDENCIES: MagicMissile, Sample, aura.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class FungalSpinnerSprite : public MobSprite {
public:
	// Java: public FungalSpinnerSprite() (:26-47).
	FungalSpinnerSprite();

	// Java: @Override public void link(Char ch) (:49-59).
	void link(Char& ch);

	// Java: public void zap(int cell) (:61-75). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(MovieClip.Animation anim)
	// (:77-82).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:84-87). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
