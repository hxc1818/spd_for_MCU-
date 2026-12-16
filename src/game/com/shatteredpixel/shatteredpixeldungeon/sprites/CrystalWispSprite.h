// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/CrystalWispSprite.java (166 lines): the abstract
// crystal wisp's animation set, its floating bob, its zap/attack halo flashes
// and the Blue/Green/Red variants.
//
// PORTED: the constructor's animation table, zap()/attack()'s call into
// CharSprite, link(), die(), kill(), onComplete()'s zap branch, place()/point()
// baseY tracking, update()'s sine bob and shadow offset, turnTo()'s no-op and
// the variants' offsets and blood().
// REPRESENTATION: texture( Assets.Sprites.CRYSTAL_WISP ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x14 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants.
//   * TorchHalo, Beam, Sample and the AlphaTweener halo flashes are unported,
//     so no halo field exists and those branches are omitted.
//   * point(PointF) SHADOWS Visual::point (non-virtual); link(Char)/zap(int)/
//     attack(int)/die()/turnTo() shadow CharSprite members too.
// UNPORTED DEPENDENCIES: TorchHalo, Beam, Sample.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class CrystalWispSprite : public MobSprite {
public:
	// Java: public void zap(int cell) (:44-63). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void attack(int cell) (:65-75). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void link(Char ch) (:77-89).
	void link(Char& ch);

	// Java: @Override public void die() (:91-97). SHADOW.
	void die();

	// Java: @Override public void kill() (:99-105).
	void kill() override;

	// Java: @Override public void onComplete(Animation anim) (:107-114).
	void onComplete(Animation& anim) override;

	// Java: @Override public void place(int cell) (:118-122). SHADOW.
	void place(int cell);

	// Java: @Override public PointF point(PointF p) (:124-129). SHADOW.
	watabou::utils::PointF& point(watabou::utils::PointF& p);

	// Java: @Override public void update() (:131-145).
	void update() override;

	// Java: @Override public void turnTo(int from, int to) (:147-150).
	void turnTo(int from, int to);

	// Java: public static class Blue (:152-160), Green (:162-170),
	// Red (:172-180).
	class Blue;
	class Green;
	class Red;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit CrystalWispSprite(int texOffset);

	// Java: protected abstract int texOffset() (:152).
	virtual int texOffset() = 0;

private:
	// Java: private float baseY = Float.NaN; (:116)
	float baseY = 0.0f;
	bool baseYSet = false;
};

// Java: public static class Blue (:152-160).
class CrystalWispSprite::Blue : public CrystalWispSprite {
public:
	Blue();

	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Green (:162-170).
class CrystalWispSprite::Green : public CrystalWispSprite {
public:
	Green();

	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Red (:172-180).
class CrystalWispSprite::Red : public CrystalWispSprite {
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
