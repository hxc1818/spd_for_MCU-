// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalGuardianSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/CrystalGuardianSprite.java (93 lines): the abstract
// crystal guardian's animation set (with a per-colour frame offset), its
// crumple animation and the Blue/Green/Red variants.
//
// PORTED: the constructor's animation table, crumple()/endCrumple(), link()'s
// control flow, and the three variants' offsets and blood().
// REPRESENTATION: texture( Assets.Sprites.CRYSTAL_GUARDIAN ) is omitted
// (Texture::get); the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so
// frame ids and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants to override.
//   * The CrystalGuardian mob is unported, so link()'s
//     `instanceof CrystalGuardian && recovering()` branch is a no-op.
//   * scale.set(1.25f) is kept (Java's "temporary" 15x19 note).
//   * link(Char) SHADOWS CharSprite::link (non-virtual here).
// UNPORTED DEPENDENCIES: CrystalGuardian.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class CrystalGuardianSprite : public MobSprite {
public:
	// Java: public void crumple() (:44-46).
	void crumple();

	// Java: public void endCrumple() (:48-52).
	void endCrumple();

	// Java: @Override public void link(Char ch) (:54-59).
	void link(Char& ch);

	// Java: public static class Blue (:63-71), Green (:73-81), Red (:83-91).
	class Blue;
	class Green;
	class Red;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit CrystalGuardianSprite(int texOffset);

	// Java: protected abstract int texOffset() (:39).
	virtual int texOffset() = 0;

private:
	// Java: private Animation crumple; (:32). NAME DEVIATION: crumple_.
	spd::Ref<Animation> crumple_;
};

// Java: public static class Blue (:63-71).
class CrystalGuardianSprite::Blue : public CrystalGuardianSprite {
public:
	Blue();

	// SHADOW: CharSprite::blood is non-virtual here.
	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Green (:73-81).
class CrystalGuardianSprite::Green : public CrystalGuardianSprite {
public:
	Green();

	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Red (:83-91).
class CrystalGuardianSprite::Red : public CrystalGuardianSprite {
public:
	Red();

	int blood();

protected:
	int texOffset() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
