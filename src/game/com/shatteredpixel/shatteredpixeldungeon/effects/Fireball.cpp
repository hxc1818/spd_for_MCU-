// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Fireball.
// See Fireball.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using scenes::PixelScene;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;

void Fireball::setTextures(const spd::Ref<Texture>& tall,
                           const spd::Ref<Texture>& shortSheet) {
	tallTexture_ = tall;
	shortTexture_ = shortSheet;
}

// Java: public Fireball() (:30-33)
Fireball::Fireball() : Fireball(second) {
	second = !second;
}

// Java: public Fireball(boolean second) (:35-65)
Fireball::Fireball(bool isSecond) {
	const bool isLandscape = PixelScene::landscape();
	// Java: texture( "effects/fireball-tall.png" ) / fireball-short.png.
	// setTextures() can pre-inject the sheet; otherwise it is resolved through
	// the texture cache (null headless, like Speck).
	spd::Ref<Texture>& sheetRef = isLandscape ? tallTexture_ : shortTexture_;
	if (sheetRef == nullptr) {
		sheetRef = Texture::get(isLandscape
		                            ? Assets::Effects::FIREBALL_TALL
		                            : Assets::Effects::FIREBALL_SHORT);
	}
	setTexture(sheetRef);

	if (sheetRef != nullptr) {
		const int frameSize = isLandscape ? 61 : 47;
		TextureFilm frames(sheetRef, frameSize, frameSize);
		spd::Ref<Animation> anim = spd::makeRef<Animation>(24, true);
		anim->setFrames(frames,
		                {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
		                 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23});
		play(anim);
	}

	// second fireball is flipped and has its animation offset
	if (isSecond && curAnim != nullptr) {
		flipHorizontal = true;
		curFrame = 12;
		frame(curAnim->frames[static_cast<size_t>(curFrame)]);
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
