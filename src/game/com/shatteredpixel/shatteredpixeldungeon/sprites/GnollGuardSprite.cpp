// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollGuardSprite.
// See GnollGuardSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollGuardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EarthParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GnollGuardSprite() (:25-44)
GnollGuardSprite::GnollGuardSprite() {
	// Java: texture( Assets.Sprites.GNOLL_GUARD );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GNOLL_GUARD, 12, 16);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(12, true, frames, {4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {2, 3, 0});

	die_ = headless::animation(12, false, frames, {8, 9, 10});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:46-53)
void GnollGuardSprite::link(Char& ch) {
	CharSprite::link(ch);

	// Java: if (ch instanceof GnollGuard && ((GnollGuard) ch).hasSapper())
	//           setupArmor();
	if (std::strcmp(
	        ch.javaClassName(),
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard") ==
	        0 &&
	    static_cast<mobs::GnollGuard*>(&ch)->hasSapper()) {
		setupArmor();
	}
}

// Java: public void setupArmor() (:55-64)
void GnollGuardSprite::setupArmor() {
	if (earthArmor == nullptr) {
		earthArmor = CharSprite::emitter();
		if (earthArmor != nullptr) {
			earthArmor->fillTarget = false;
			earthArmor->y = heightScaled() / 2.0f;
			earthArmor->x = 2 * scale.x;
			earthArmor->width = widthScaled() - 4 * scale.x;
			earthArmor->height = heightScaled() - 10 * scale.y;
			// Java: earthArmor.pour(EarthParticle.SMALL, 0.15f);
			earthArmor->pour(effects::particles::EarthParticle::SMALL, 0.15f);
		}
	}
}

// Java: public void loseArmor() (:66-71)
void GnollGuardSprite::loseArmor() {
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

// Java: @Override public void update() (:73-81)
void GnollGuardSprite::update() {
	MobSprite::update();
	if (earthArmor != nullptr) {
		earthArmor->visible = visible;
	}
}

// Java: @Override public void die() (:83-89)
void GnollGuardSprite::die() {
	MobSprite::die();
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

// Java: @Override public void kill() (:91-99)
void GnollGuardSprite::kill() {
	MobSprite::kill();
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
