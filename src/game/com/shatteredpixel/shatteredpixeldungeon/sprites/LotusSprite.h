// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.LotusSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/LotusSprite.java (99 lines): the wand-of-regrowth
// lotus's single-frame animation set, its back placement and its grass VFX
// bookkeeping.
//
// PORTED: the constructor's animation table, place()'s sendToBack,
// turnTo()'s no-op, update()'s forced visibility, and die()/kill()'s emitter
// shutdown loop.
// REPRESENTATION: texture( Assets.Sprites.LOTUS ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 19x16 frame size are exact and the UVs are the sheet's when it loads.
//   * WandOfRegrowth::Lotus is only forward-declared in the ported header, so
//     link()'s `instanceof`/inRange grass-emitter setup is a documented no-op.
//   * link(Char) and place(int) SHADOW CharSprite members (non-virtual here).
//   * CellEmitter, LeafParticle and the emitter pool are unported, so
//     grassVfx stays empty.
// UNPORTED DEPENDENCIES: WandOfRegrowth::Lotus, CellEmitter,
// LeafParticle.
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class LotusSprite : public MobSprite {
public:
	// Java: public LotusSprite() (:37-61).
	LotusSprite();

	// Java: @Override public void link(Char ch) (:63-80).
	void link(Char& ch);

	// Java: @Override public void place(int cell) (:82-85).
	void place(int cell);

	// Java: @Override public void turnTo(int from, int to) (:87-90).
	void turnTo(int from, int to);

	// Java: @Override public void update() (:92-96).
	void update() override;

	// Java: @Override public void die() (:98-108). SHADOW.
	void die();

	// Java: @Override public void kill() (:110-120).
	void kill() override;

private:
	// Java: private ArrayList<Emitter> grassVfx; (:32)
	std::vector<watabou::noosa::particles::Emitter*> grassVfx;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
