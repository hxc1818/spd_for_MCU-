// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GhostSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GhostSprite.java (67 lines): the ghost's animation
// set, light-mode draw and death particles.
//
// PORTED: the constructor's animation table, draw()'s call order and
// blood().
// REPRESENTATION: texture( Assets.Sprites.GHOST ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 14x15 frame size are exact and the UVs are the sheet's when it loads.
// The light-mode draw now sets Renderer's additive blend (Renderer::BlendMode);
// die() starts the ported ShaftParticle and Speck.LIGHT emitters through the
// scene emitter pool (both are skipped when no GameScene is active).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GhostSprite : public MobSprite {
public:
	// Java: public GhostSprite() (:28-49).
	GhostSprite();

	// Java: @Override public void draw() (:51-55).
	void draw() override;

	// Java: @Override public void die() (:57-61). SHADOW.
	void die();

	// Java: @Override public int blood() (:63-66). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
