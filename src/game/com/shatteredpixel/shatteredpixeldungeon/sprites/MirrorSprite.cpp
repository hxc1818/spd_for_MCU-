// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MirrorSprite.
// See MirrorSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public MirrorSprite() (:38-43)
MirrorSprite::MirrorSprite() {
	// Java: texture( Dungeon.hero != null ? Dungeon.hero.heroClass
	//                    .spritesheet() : HeroClass.WARRIOR.spritesheet() );
	setTexture(watabou::noosa::Texture::get(
	    Dungeon::hero != nullptr ? HeroSprite::sheetFor(Dungeon::hero->heroClass)
	                             : HeroSprite::sheetFor(hero::HeroClass::WARRIOR)));
	updateArmor(0);
	idle();
}

// Java: @Override public void link(Char ch) (:45-49)
void MirrorSprite::link(Char& ch) {
	CharSprite::link(ch);
	updateArmor();
}

// Java: @Override public void bloodBurstA(PointF from, int damage) (:51-54)
void MirrorSprite::bloodBurstA(const watabou::utils::PointF& from,
                               int damage) {
	(void)from;
	(void)damage;
}

// Java: public void updateArmor() (:56-58)
void MirrorSprite::updateArmor() {
	// Java: updateArmor( ((MirrorImage)ch).armTier ); -- MirrorImage::act()
	// does not push armTier into the sprite, so the tier-0 set is kept.
	updateArmor(0);
}

// Java: public void updateArmor(int tier) (:60-79)
void MirrorSprite::updateArmor(int tier) {
	const watabou::noosa::TextureFilm tiers = HeroSprite::tiers();
	const watabou::noosa::TextureFilm film(tiers, tier, FRAME_WIDTH,
	                                       FRAME_HEIGHT);

	idle_ = headless::animation(1, true, film, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(20, true, film, {2, 3, 4, 5, 6, 7});

	die_ = headless::animation(20, false, film, {0});

	attack_ = headless::animation(15, false, film, {13, 14, 15, 0});

	idle();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
