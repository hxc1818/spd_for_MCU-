// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.VaultTokenDoorSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   VaultTokenDoorSprite.java (49 lines)
//
// WHAT THIS IS: the vault token door's single-frame animation set and its
// door-aligned placement.
//
// PORTED: the constructor (perspective raise and render/visibility flags
// included), the idle/run/attack/die clone table and link()'s renderShadow
// reset.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.VAULT_TOKENS_DOOR ) is
// omitted -- Assets/TextureCache are unported. The film comes from
// SpritesAMFrames.h, so frame ids and the 16x16 frame size are exact and
// only the UVs are placeholders.
//   * link() SHADOWS its non-virtual CharSprite member.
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

class VaultTokenDoorSprite : public MobSprite {
public:
	VaultTokenDoorSprite();

	// Java: @Override public void link(Char ch) (:45-48). SHADOW.
	void link(Char& ch);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
