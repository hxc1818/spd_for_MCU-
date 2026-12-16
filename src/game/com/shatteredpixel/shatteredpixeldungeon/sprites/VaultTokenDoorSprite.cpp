// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.VaultTokenDoorSprite.
// See VaultTokenDoorSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultTokenDoorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public VaultTokenDoorSprite () (:30-43)
VaultTokenDoorSprite::VaultTokenDoorSprite() {
	perspectiveRaise = 4 / 16.0f;  // 2 pixels less, to align with door visuals
	renderShadow = false;
	visibleOutOfFFOV = true;

	// Java: texture(Assets.Sprites.VAULT_TOKENS_DOOR );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::VAULT_TOKENS_DOOR, 16, 16);

	idle_ = headless::animation(1, false, frames, {0});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	die_ = headless::clone(idle_);

	play(idle_);
}

// Java: @Override public void link(Char ch) (:45-48)
void VaultTokenDoorSprite::link(Char& ch) {
	CharSprite::link(ch);
	renderShadow = false;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
