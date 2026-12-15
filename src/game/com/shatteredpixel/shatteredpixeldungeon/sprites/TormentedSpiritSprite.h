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
// REPRESENTATION DECISIONS: texture( Assets.Sprites.WRAITH ) is omitted --
// Assets/TextureCache are unported. The film comes from SpritesAMFrames.h,
// so frame ids and the 14x15 frame size are exact and only the UVs are
// placeholders.
//
// UNPORTED DEPENDENCIES: Assets (texture).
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
