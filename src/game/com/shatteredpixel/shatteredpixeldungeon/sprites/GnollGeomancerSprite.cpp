// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollGeomancerSprite.
// See GnollGeomancerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollGeomancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGeomancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EarthParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// GnollGeomancer.RockArmor's dotted JVM name (the registry identity in
// GnollGeomancer.cpp).
constexpr const char* kRockArmorName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
    "RockArmor";

}  // namespace

// Java: public GnollGeomancerSprite() (:31-39)
GnollGeomancerSprite::GnollGeomancerSprite() {
	// Java: texture( Assets.Sprites.GNOLL_GEOMANCER );
	updateAnims();
	scale.set(1.25f);
}

// Java: @Override public void link(Char ch) (:41-50)
void GnollGeomancerSprite::link(Char& ch) {
	CharSprite::link(ch);

	// Java: if (ch instanceof GnollGeomancer && ((GnollGeomancer) ch)
	//           .hasSapper()) setupArmor();
	if (std::strcmp(
	        ch.javaClassName(),
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	        "GnollGeomancer") == 0 &&
	    static_cast<mobs::GnollGeomancer*>(&ch)->hasSapper()) {
		setupArmor();
	}
	// Java: if (ch != null && (ch.buff(RockArmor.class) != null) != isStatue)
	//           { isStatue = !isStatue; updateAnims(); }
	if ((ch.buff(kRockArmorName) != nullptr) != isStatue) {
		isStatue = !isStatue;
		updateAnims();
	}
}

// Java: private void updateAnims() (:52-63)
void GnollGeomancerSprite::updateAnims() {
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GNOLL_GEOMANCER, 12, 16);

	const int ofs = isStatue ? 21 : 0;

	idle_ = headless::animation(
	    isStatue ? 1 : 2, true, frames,
	    {ofs + 0, ofs + 0, ofs + 0, ofs + 1, ofs + 0, ofs + 0, ofs + 1,
	     ofs + 1});

	run_ = headless::animation(12, true, frames,
	                          {ofs + 4, ofs + 5, ofs + 6, ofs + 7});

	attack_ = headless::animation(12, false, frames,
	                             {ofs + 2, ofs + 3, ofs + 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames,
	                          {ofs + 8, ofs + 9, ofs + 10});

	play(idle_);

	// Java calls play(idle) twice (:61-62).
	play(idle_);
}

// Java: public void setupArmor() (:65-75)
void GnollGeomancerSprite::setupArmor() {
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

// Java: public void loseArmor() (:77-82)
void GnollGeomancerSprite::loseArmor() {
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

// Java: @Override public void update() (:84-92)
void GnollGeomancerSprite::update() {
	MobSprite::update();
	if (earthArmor != nullptr) {
		earthArmor->visible = visible;
	}
}

// Java: @Override public void die() (:94-101)
void GnollGeomancerSprite::die() {
	MobSprite::die();
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

// Java: @Override public void kill() (:103-111)
void GnollGeomancerSprite::kill() {
	MobSprite::kill();
	if (earthArmor != nullptr) {
		earthArmor->on = false;
		earthArmor = nullptr;
	}
}

// Java: @Override public void onComplete(Animation anim) (:113-119)
void GnollGeomancerSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public void idle() (:121-128)
void GnollGeomancerSprite::idle() {
	CharSprite::idle();
	// Java: if (ch != null &&
	//   (ch.buff(GnollGeomancer.RockArmor.class) != null) != isStatue)
	//   { isStatue = !isStatue; updateAnims(); }
	if (ch != nullptr && (ch->buff(kRockArmorName) != nullptr) != isStatue) {
		isStatue = !isStatue;
		updateAnims();
	}
}

// Java: @Override public int blood() (:130-133)
int GnollGeomancerSprite::blood() {
	return isStatue ? 0x555555 : MobSprite::blood();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
