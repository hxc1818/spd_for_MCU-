// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.GnollGuardSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollGuardSprite.java (91 lines): the gnoll guard's
// animation set and its earth-armor emitter.
//
// PORTED: the constructor's animation table, link()'s armor setup,
// setupArmor()/loseArmor(), update(), die() and kill().
// REPRESENTATION: texture( Assets.Sprites.GNOLL_GUARD ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x16 frame size are exact and only the UVs are placeholders.
// link(Char) SHADOWS CharSprite::link (non-virtual here). The GnollGuard mob is
// unported, so link()'s `instanceof GnollGuard && hasSapper()` branch is a
// documented no-op. The emitter pool is unported, so earthArmor is always null
// and its branches are inert; EarthParticle is unported too.
// UNPORTED DEPENDENCIES: Assets (texture), GnollGuard, emitter pool,
// EarthParticle.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GnollGuardSprite : public MobSprite {
public:
	// Java: public GnollGuardSprite() (:25-44).
	GnollGuardSprite();

	// Java: @Override public void link(Char ch) (:46-53).
	void link(Char& ch);

	// Java: public void setupArmor() (:55-64).
	void setupArmor();

	// Java: public void loseArmor() (:66-71).
	void loseArmor();

	// Java: @Override public void update() (:73-81).
	void update() override;

	// Java: @Override public void die() (:83-89). SHADOW.
	void die();

	// Java: @Override public void kill() (:91-99).
	void kill() override;

private:
	// Java: private Emitter earthArmor; (:23)
	watabou::noosa::particles::Emitter* earthArmor = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
