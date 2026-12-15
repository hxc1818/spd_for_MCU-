// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WardSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   WardSprite.java (135 lines)
//
// WHAT THIS IS: the warding wand's Ward NPC sprite: six per-tier single-frame
// idles (each an arbitrary uvRect, not a grid cell), tier-driven animation
// rebuilds, the death-ray zap, the fade-out death and the floating tier > 3
// bob.
//
// PORTED: the constructor's six tier idles, zap()'s call order, turnTo()'s
// "do nothing", die()'s idle reset + burst + AlphaTweener fade, resetColor()'s
// brightness ramp, linkVisuals()'s tier selection (Ward's tier or the 5
// default), updateTier()'s animation rebuild/flags/shadow geometry, place()'s
// baseY capture, update()'s bob and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.WARDS ) is omitted --
// Assets/TextureCache are unported. Java's `texture.uvRect(...)` frames are
// rebuilt on a headless placeholder film (64x16 cells), so each tier frame's
// exact pixel size is preserved and only the absolute UVs are placeholders.
//   * Image::frame only derives width/height from a real texture, so
//     updateTier() applies the tier frame's pixel size explicitly; Java's
//     `height()` in the perspectiveRaise expression therefore keeps its value.
//   * `(WandOfWarding.Ward) ch` has no RTTI: the port tests the dotted class
//     names (Ward and its WardSentry subclass) and static_casts, the
//     DM300Sprite convention.
//   * zap()'s bolt/beam and Sample are effect wiring: the beam is only added
//     when a parent group exists (Java NPEs otherwise, the MobSprite
//     convention), and the particle burst is guarded because the emitter pool
//     is unported. onZapComplete() IS gameplay and always runs.
//   * die()'s anonymous AlphaTweener becomes WardFadeTweener; parent.erase(this)
//     is omitted for the reason MobSprite documents (a tweener cannot erase
//     itself while its update runs).
//   * zap(int)/turnTo(int,int)/die()/resetColor()/place(int) SHADOW their
//     non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: Assets (texture/sounds), Sample, MagicMissile
// particles, emitter pool, GameScene.effect.
#pragma once

#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class WardSprite : public MobSprite {
public:
	WardSprite();

	// Java: @Override public void zap( int pos ) (:63-77). SHADOW.
	using CharSprite::zap;
	void zap(int pos);

	// Java: @Override public void turnTo(int from, int to) (:79-82). SHADOW.
	void turnTo(int from, int to);

	// Java: @Override public void die() (:84-98). SHADOW.
	void die();

	// Java: @Override public void resetColor() (:100-109). SHADOW.
	void resetColor();

	// Java: @Override public void linkVisuals(Char ch) (:111-119).
	void linkVisuals(Char& ch) override;

	// Java: public void updateTier(int tier) (:121-147).
	void updateTier(int tier);

	// Java: @Override public void place(int cell) (:151-154). SHADOW.
	void place(int cell);

	// Java: @Override public void update() (:156-165).
	void update() override;

	// Java: @Override public int blood() (:167-169). SHADOW.
	int blood();

private:
	// Java: private Animation tierIdles[] = new Animation[7]; (:37)
	spd::Ref<Animation> tierIdles[7];

	// Java: private float baseY = Float.NaN; (:149)
	float baseY = std::numeric_limits<float>::quiet_NaN();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
