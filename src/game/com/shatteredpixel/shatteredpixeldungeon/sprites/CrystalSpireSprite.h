// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalSpireSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/CrystalSpireSprite.java (136 lines): the abstract
// crystal spire's animation set, its HP-driven idle frame, its wall
// visibility bookkeeping and the Blue/Green/Red variants.
//
// PORTED: the constructor's animation table, updateIdle()'s HP thresholds,
// link()'s updateIdle, update()/die()'s DungeonWallsTilemap skip-cell
// bookkeeping, turnTo()'s no-op and the three variants' offsets and blood().
// REPRESENTATION: texture( Assets.Sprites.CRYSTAL_SPIRE ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 29x40 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual (updateIdle() calls it at runtime).
//   * RaisedTerrainTilemap is unported, so its skipCells lines are omitted;
//     DungeonWallsTilemap and GameScene.updateMap are ported and kept.
//   * Splash.around in die() is a no-op (Splash unported).
//   * play(idle, true) is MovieClip's force overload, called qualified
//     because CharSprite::play(anim) hides it.
//   * link(Char)/die()/turnTo() SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: RaisedTerrainTilemap, Splash.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class CrystalSpireSprite : public MobSprite {
public:
	// Java: public void updateIdle() (:44-64).
	void updateIdle();

	// Java: @Override public void link(Char ch) (:66-70).
	void link(Char& ch);

	// Java: @Override public void update() (:74-92).
	void update() override;

	// Java: @Override public void die() (:94-104). SHADOW.
	void die();

	// Java: @Override public void turnTo(int from, int to) (:106-109).
	void turnTo(int from, int to);

	// Java: public static class Blue (:113-121), Green (:123-131),
	// Red (:133-141).
	class Blue;
	class Green;
	class Red;

	// Java: boolean wasVisible = false; (:72)
	bool wasVisible = false;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit CrystalSpireSprite(int texOffset);

	// Java: protected abstract int texOffset() (:111).
	virtual int texOffset() = 0;
};

// Java: public static class Blue (:113-121).
class CrystalSpireSprite::Blue : public CrystalSpireSprite {
public:
	Blue();

	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Green (:123-131).
class CrystalSpireSprite::Green : public CrystalSpireSprite {
public:
	Green();

	int blood();

protected:
	int texOffset() override;
};

// Java: public static class Red (:133-141).
class CrystalSpireSprite::Red : public CrystalSpireSprite {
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
