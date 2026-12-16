// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.VaultMirrorSprite.
// See VaultMirrorSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultMirrorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public VaultMirrorSprite () (:30-48)
VaultMirrorSprite::VaultMirrorSprite() {
	renderShadow = false;
	visibleOutOfFFOV = true;

	// Java: texture( Assets.Sprites.VAULT_MIRROR );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::VAULT_MIRROR, 16, 23);

	// 4 seconds of nothing, then shine animation.
	idle_ = headless::animation(
	    15, true, frames,
	    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	     0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	die_ = headless::clone(idle_);

	play(idle_);
}

// Java: @Override public void turnTo(int from, int to) (:50-53)
void VaultMirrorSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
	flipHorizontal = false;
}

// Java: @Override public void link(Char ch) (:55-59)
void VaultMirrorSprite::link(Char& ch) {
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
