// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalGuardianSprite.
// See CrystalGuardianSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalGuardian.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public CrystalGuardianSprite() (:34-62)
CrystalGuardianSprite::CrystalGuardianSprite(int texOffset) {
	// Java: texture( Assets.Sprites.CRYSTAL_GUARDIAN );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRYSTAL_GUARDIAN, 12, 15);

	const int c = texOffset;

	idle_ = headless::animation(2, true, frames,
	                            {0 + c, 0 + c, 0 + c, 0 + c, 0 + c, 1 + c,
	                             1 + c});

	run_ = headless::animation(15, true, frames,
	                          {2 + c, 3 + c, 4 + c, 5 + c, 6 + c, 7 + c});

	attack_ = headless::animation(12, false, frames, {8 + c, 9 + c, 10 + c});

	die_ = headless::animation(5, false, frames,
	                          {11 + c, 12 + c, 13 + c, 14 + c, 15 + c, 15 + c});

	crumple_ = headless::clone(die_);

	// Java: this is temporary, as ideally the sprite itself should be scaled
	// to 15x19 or so.
	scale.set(1.25f);

	play(idle_);
}

// Java: public void crumple() (:44-46)
void CrystalGuardianSprite::crumple() {
	play(crumple_);
}

// Java: public void endCrumple() (:48-52)
void CrystalGuardianSprite::endCrumple() {
	if (curAnim == crumple_) {
		idle();
	}
}

// Java: @Override public void link(Char ch) (:54-59)
void CrystalGuardianSprite::link(Char& ch) {
	CharSprite::link(ch);
	// Java: if (ch instanceof CrystalGuardian && ((CrystalGuardian) ch)
	//           .recovering()) crumple();
	if (std::strcmp(
	        ch.javaClassName(),
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	        "CrystalGuardian") == 0 &&
	    static_cast<mobs::CrystalGuardian*>(&ch)->recovering()) {
		crumple();
	}
}

// Java: public static class Blue (:63-71)
CrystalGuardianSprite::Blue::Blue() : CrystalGuardianSprite(0) {}

int CrystalGuardianSprite::Blue::texOffset() {
	return 0;
}

int CrystalGuardianSprite::Blue::blood() {
	return 0xFF8EE3FF;
}

// Java: public static class Green (:73-81)
CrystalGuardianSprite::Green::Green() : CrystalGuardianSprite(21) {}

int CrystalGuardianSprite::Green::texOffset() {
	return 21;
}

int CrystalGuardianSprite::Green::blood() {
	return 0xFF85FFC8;
}

// Java: public static class Red (:83-91)
CrystalGuardianSprite::Red::Red() : CrystalGuardianSprite(42) {}

int CrystalGuardianSprite::Red::texOffset() {
	return 42;
}

int CrystalGuardianSprite::Red::blood() {
	return 0xFFFFBB33;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
