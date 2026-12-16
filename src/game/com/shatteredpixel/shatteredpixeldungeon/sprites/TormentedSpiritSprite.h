// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.TormentedSpiritSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   TormentedSpiritSprite.java (53 lines)
//
// WHAT THIS IS: the tormented spirit's animation set (a shifted window of the
// wraith film) and its dark-red blood colour.
//
// PORTED: the constructor's animation table (frame offset c = 9, fps, loop
// flags and frame ids) and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.WRAITH ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 14x15 frame size are exact and the UVs are the sheet's when it loads.
//
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class TormentedSpiritSprite : public MobSprite {
public:
	TormentedSpiritSprite();

	// Java: @Override public int blood() (:48-51). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
