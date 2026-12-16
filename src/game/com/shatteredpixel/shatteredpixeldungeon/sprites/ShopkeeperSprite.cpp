// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ShopkeeperSprite.
// See ShopkeeperSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShopkeeperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public ShopkeeperSprite() (:32-49)
ShopkeeperSprite::ShopkeeperSprite() {
	// Java: texture( Assets.Sprites.KEEPER );
	const watabou::noosa::TextureFilm film = sheet(Assets::Sprites::KEEPER, 14, 14);

	idle_ = headless::animation(10, true, film, {1, 1, 1, 1, 1, 0, 0, 0, 0});

	die_ = headless::animation(20, false, film, {0});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	idle();
}

// Java: @Override public void onComplete( Animation anim ) (:51-64)
void ShopkeeperSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (visible && &anim == idle_.get()) {
		if (coin == nullptr && parent != nullptr) {
			coin = spd::makeRef<watabou::noosa::particles::PixelParticle>();
			parent->add(coin);
		}
		if (coin != nullptr) {
			coin->reset(x + (flipHorizontal ? 0 : 13), y + 7, 0xFFFF00, 1, 0.5f);
			coin->speed.y = -40;
			coin->acc.y = +160;
		}
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
