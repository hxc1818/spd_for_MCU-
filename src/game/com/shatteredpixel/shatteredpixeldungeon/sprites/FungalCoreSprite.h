// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FungalCoreSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/FungalCoreSprite.java (78 lines): the fungal core's
// single-frame animation set, its wall-visibility bookkeeping and blood().
//
// PORTED: the constructor's animation table (all fps-0 single frames),
// update()/die()'s DungeonWallsTilemap skip-cell bookkeeping, turnTo()'s no-op
// and blood().
// REPRESENTATION: texture( Assets.Sprites.FUNGAL_CORE ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 27x27 frame size are exact and only the UVs are placeholders.
// RaisedTerrainTilemap is unported, so its skipCells lines are omitted;
// GameScene.updateMap is ported and kept.
// UNPORTED DEPENDENCIES: Assets (texture), RaisedTerrainTilemap.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class FungalCoreSprite : public MobSprite {
public:
	// Java: public FungalCoreSprite() (:26-46).
	FungalCoreSprite();

	// Java: @Override public void update() (:50-70).
	void update() override;

	// Java: @Override public void die() (:72-82). SHADOW.
	void die();

	// Java: @Override public void turnTo(int from, int to) (:84-87).
	void turnTo(int from, int to);

	// Java: @Override public int blood() (:89-92). SHADOW.
	int blood();

private:
	// Java: boolean wasVisible = false; (:48)
	bool wasVisible = false;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
