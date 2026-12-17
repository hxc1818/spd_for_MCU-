// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.ShamanSprite (SPN v4.0.3)
//
// Faithful port of sprites/ShamanSprite.java (132 lines): the abstract shaman
// sprite -- per-variant frame offset, its bolt type, the zap magic-missile and
// the zap-returns-to-idle completion -- plus the Red, Blue, Purple and Vault
// variants.
//
// PORTED: the constructor's animation table (per-variant frame offset,
// zap = attack.clone()), zap()'s super.zap + MagicMissile.boltFromChar with the
// onZapComplete callback, onComplete()'s zap branch, and every variant's
// texOffset() and boltType.
// REPRESENTATION: texture( Assets.Sprites.SHAMAN ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from the constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants (ElementalSprite's
//     pattern).
//   * The ((Shaman)ch) callback cast is done through the JVM class names of
//     Shaman's subclasses (-fno-rtti); a non-Shaman throws Java's
//     ClassCastException instead of an unchecked static_cast.
//   * MagicMissile is ported, but boltFromChar() still refuses loudly when the
//     target char has a sprite (its destinationCenter seam, see MagicMissile.h);
//     with a headless target the tile branch runs. The ZAP sound is real
//     (Sample is ported).
//   * zap(int) SHADOWS CharSprite::zap (non-virtual here).
// UNPORTED DEPENDENCIES: none beyond MagicMissile's documented seam.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class ShamanSprite : public MobSprite {
public:
	// Java: public void zap( int cell ) (:63-78). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:80-86).
	void onComplete(Animation& anim) override;

	// Java: public static class Red (:88-97), Blue (:99-108),
	// Purple (:110-119), Vault (:121-130).
	class Red;
	class Blue;
	class Purple;
	class Vault;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit ShamanSprite(int texOffset);

	// Java: protected abstract int texOffset() (:35).
	virtual int texOffset() = 0;

	// Java: protected int boltType; (:33)
	int boltType = 0;
};

// Java: public static class Red extends ShamanSprite (:88-97).
class ShamanSprite::Red : public ShamanSprite {
public:
	Red();

protected:
	int texOffset() override;
};

// Java: public static class Blue extends ShamanSprite (:99-108).
class ShamanSprite::Blue : public ShamanSprite {
public:
	Blue();

protected:
	int texOffset() override;
};

// Java: public static class Purple extends ShamanSprite (:110-119).
class ShamanSprite::Purple : public ShamanSprite {
public:
	Purple();

protected:
	int texOffset() override;
};

// Java: public static class Vault extends ShamanSprite (:121-130).
class ShamanSprite::Vault : public ShamanSprite {
public:
	Vault();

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
