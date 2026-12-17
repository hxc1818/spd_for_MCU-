// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.SpellSprite.
// See SpellSprite.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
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

void SpellSprite::setProvider(SpellSpriteProvider provider) {
	provider_ = provider;
}

// Java: public SpellSprite() (:56-63)
SpellSprite::SpellSprite()
    : Image(assetTexture_ != nullptr
                ? assetTexture_
                : Texture::get(Assets::Effects::SPELL_ICONS)) {
	// Java: texture( Assets.Effects.SPELL_ICONS ); -- an injected sheet wins.
	if (assetTexture_ == nullptr && texture != nullptr) {
		assetTexture_ = texture;
	}

	if (!film_ && texture != nullptr) {
		film_ = spd::makeRef<TextureFilm>(texture, SIZE);
	}
}

// Java: public void reset( int index ) (:65-73)
void SpellSprite::reset(int index) {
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

	if (target != nullptr) {
		if (target->sprite != nullptr) {
			// Java: x = target.sprite.center().x - SIZE / 2;
			//       y = target.sprite.y - SIZE;
			// TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
			// (Char.cpp) must land before Char.sprite can be non-null.
			spd::throwJavaException(
			    "UnsupportedOperationException",
			    "SpellSprite::update: Char.sprite back-reference is a Wave 42 "
			    "seam (SpellSprite.java:78-81)");
		}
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
	if (ch.sprite == nullptr) {
		// Java would NPE on ch.sprite.visible; headless there is nothing to
		// anchor the icon to.
		return;
	}
	if (ch.sprite != nullptr) {
		// Java: if (!ch.sprite.visible) return;
		// TODO(Wave 42 lane A): Char::move()/moveSprite() sprite branches
		// (Char.cpp) must land before Char.sprite can be non-null.
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "SpellSprite::show: Char.sprite back-reference is a Wave 42 seam "
		    "(SpellSprite.java:128)");
	}

	auto old = all.find(&ch);
	if (old != all.end() && old->second != nullptr) {
		old->second->kill();
	}

	if (provider_ == nullptr) {
		return;
	}
	spd::Ref<SpellSprite> sprite = provider_();
	if (sprite == nullptr) {
		return;
	}
	sprite->target = &ch;
	sprite->reset(index);
	sprite->hardlight(r, g, b);
	sprite->revive();
	all[&ch] = sprite.get();
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
