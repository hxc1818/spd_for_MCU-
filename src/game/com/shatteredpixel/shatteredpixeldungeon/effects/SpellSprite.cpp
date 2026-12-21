// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.SpellSprite.
// See SpellSprite.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"

#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using watabou::noosa::Game;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;

void SpellSprite::setTexture(const spd::Ref<Texture>& icons) {
	assetTexture_ = icons;
}

// Java: public SpellSprite() (:56-63)
SpellSprite::SpellSprite() {
	resolveSheet();
}

// Retrying resolution shared by the constructor and reset(). Java assumes the
// assets are loaded; the port can construct the scene's recycled spell sprite
// before the HAL asset loader is installed, and a miss must not be final.
void SpellSprite::resolveSheet() {
	// Java: texture( Assets.Effects.SPELL_ICONS ); -- an injected sheet wins.
	if (assetTexture_ == nullptr) {
		assetTexture_ = Texture::get(Assets::Effects::SPELL_ICONS);
	}

	if (film_ == nullptr && assetTexture_ != nullptr) {
		film_ = spd::makeRef<TextureFilm>(assetTexture_, SIZE);
	}

	// A recycled sprite created before a late install still has no texture;
	// adopt the now-available sheet (reset() sets the frame right after).
	if (texture == nullptr && assetTexture_ != nullptr) {
		watabou::noosa::Image::setTexture(assetTexture_);
	}
}

// Java: public void reset( int index ) (:65-73)
void SpellSprite::reset(int index) {
	if (film_ == nullptr || texture == nullptr) {
		// Retry a lookup that missed before the asset loader was installed.
		resolveSheet();
	}
	if (film_ == nullptr) {
		// Headless: no spell-icon sheet, so there is no frame to show.
		return;
	}
	const watabou::utils::RectF* frameRect = film_->get(index);
	SPD_ASSERT(frameRect != nullptr, "SpellSprite::reset: no such frame");
	if (frameRect != nullptr) {
		frame(*frameRect);
	}
	origin.set(width / 2, height / 2);

	phase = Phase::FADE_IN;

	duration = FADE_IN_TIME;
	passed = 0;
}

// Java: @Override public void update() (:75-113)
void SpellSprite::update() {
	Image::update();

	if (target != nullptr && target->sprite != nullptr) {
		// Java: x = target.sprite.center().x - SIZE / 2;
		//       y = target.sprite.y - SIZE;
		x = target->sprite->center().x - SIZE / 2.0f;
		y = target->sprite->y - SIZE;
	}

	if (target == nullptr) {
		return;
	}

	switch (phase) {
	case Phase::FADE_IN:
		alpha(passed / duration);
		scale.set(passed / duration);
		break;
	case Phase::STATIC:
		break;
	case Phase::FADE_OUT:
		alpha(1 - passed / duration);
		break;
	}

	if ((passed += Game::elapsed) > duration) {
		switch (phase) {
		case Phase::FADE_IN:
			phase = Phase::STATIC;
			duration = STATIC_TIME;
			break;
		case Phase::STATIC:
			phase = Phase::FADE_OUT;
			duration = FADE_OUT_TIME;
			break;
		case Phase::FADE_OUT:
			kill();
			break;
		}

		passed = 0;
	}
}

// Java: @Override public void kill() (:115-119)
void SpellSprite::kill() {
	Image::kill();
	all.erase(target);
}

// Java: public static void show( Char ch, int index ) (:121-123)
void SpellSprite::show(Char& ch, int index) {
	show(ch, index, 1, 1, 1);
}

// Java: public static void show( Char ch, int index, float r, float g, float b )
// (:125-145)
void SpellSprite::show(Char& ch, int index, float r, float g, float b) {
	if (ch.sprite == nullptr || !ch.sprite->visible) {
		// Java NPEs on a null sprite; headless there is nothing to anchor to.
		// An invisible sprite is Java's early return.
		return;
	}

	const auto old = all.find(&ch);
	if (old != all.end()) {
		if (const spd::Ref<SpellSprite> dying = old->second.lock()) {
			dying->kill();
		}
	}

	// Java: SpellSprite sprite = GameScene.spellSprite();
	// GameScene::spellSprite() returns null when no scene is active, where
	// Java would NPE on scene.
	spd::Ref<SpellSprite> sprite = scenes::GameScene::spellSprite();
	if (sprite == nullptr) {
		return;
	}
	sprite->target = &ch;
	sprite->reset(index);
	sprite->hardlight(r, g, b);
	sprite->revive();
	all[&ch] = sprite;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
