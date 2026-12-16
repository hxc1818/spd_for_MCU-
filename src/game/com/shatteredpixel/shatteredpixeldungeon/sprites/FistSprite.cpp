// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite.
// See FistSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FistSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// MagicMissile is unported. These keep each variant's bolt distinct the way
// MagicMissile.FIRE/FOLIAGE/... are.
constexpr int kBoltFire = 0;
constexpr int kBoltFoliage = 1;
constexpr int kBoltToxic = 2;
constexpr int kBoltCorrosion = 3;
constexpr int kBoltRainbow = 4;
constexpr int kBoltShadow = 5;

}  // namespace

// Java: public FistSprite() (:53-59)
FistSprite::FistSprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.FISTS );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::FISTS, 24, 17);

	idle_ = headless::animation(2, true, frames, {c + 0, c + 0, c + 1});

	run_ = headless::animation(3, true, frames, {c + 0, c + 1});

	attack_ = headless::animation(
	    static_cast<int>(std::lround(1.0f / SLAM_TIME)), false, frames,
	    {c + 0});

	zap_ = headless::animation(8, false, frames, {c + 0, c + 5, c + 6});

	die_ = headless::animation(10, false, frames,
	                          {c + 0, c + 2, c + 3, c + 4});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:61-69)
void FistSprite::link(Char& ch) {
	CharSprite::link(ch);
	if (particles == nullptr) {
		particles = createEmitter();
	}
}

// Java: @Override public void update() (:71-79)
void FistSprite::update() {
	MobSprite::update();
	if (particles != nullptr) {
		particles->visible = visible;
	}
}

// Java: @Override public void die() (:81-87)
void FistSprite::die() {
	MobSprite::die();
	if (particles != nullptr) {
		particles->on = false;
	}
}

// Java: @Override public void kill() (:89-95)
void FistSprite::kill() {
	MobSprite::kill();
	if (particles != nullptr) {
		particles->killAndErase();
	}
}

// Java: @Override public void attack(int cell) (:97-103)
void FistSprite::attack(int cell) {
	MobSprite::attack(cell);

	jump(ch->pos, ch->pos, 9, SLAM_TIME, nullptr);
}

// Java: public void zap(int cell) (:105-121)
void FistSprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar(parent, boltType, this, cell,
	//       callback { ((YogFist)ch).onZapComplete(); });
	//       Sample.INSTANCE.play( Assets.Sounds.ZAP );
	// MagicMissile and Sample are unported.
}

// Java: @Override public void onComplete(Animation anim) (:123-132)
void FistSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);
	if (&anim == attack_.get()) {
		scenes::PixelScene::shake(4, 0.2f);
	} else if (&anim == zap_.get()) {
		idle();
	}
}

// Java: public static class Burning (:134-158)
FistSprite::Burning::Burning() : FistSprite(0) {
	boltType = kBoltFire;
}

int FistSprite::Burning::texOffset() {
	return 0;
}

watabou::noosa::particles::Emitter* FistSprite::Burning::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( FlameParticle.FACTORY, 0.06f ); -- unported.
	return emitter;
}

int FistSprite::Burning::blood() {
	return 0xFFFFDD34;
}

// Java: public static class Soiled (:160-184)
FistSprite::Soiled::Soiled() : FistSprite(10) {
	boltType = kBoltFoliage;
}

int FistSprite::Soiled::texOffset() {
	return 10;
}

watabou::noosa::particles::Emitter* FistSprite::Soiled::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( LeafParticle.GENERAL, 0.06f ); -- unported.
	return emitter;
}

int FistSprite::Soiled::blood() {
	return 0xFF7F5424;
}

// Java: public static class Rotting (:186-210)
FistSprite::Rotting::Rotting() : FistSprite(20) {
	boltType = kBoltToxic;
}

int FistSprite::Rotting::texOffset() {
	return 20;
}

watabou::noosa::particles::Emitter* FistSprite::Rotting::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( Speck.factory(Speck.TOXIC), 0.25f ); -- unported.
	return emitter;
}

int FistSprite::Rotting::blood() {
	return 0xFFB8BBA1;
}

// Java: public static class Rusted (:212-236)
FistSprite::Rusted::Rusted() : FistSprite(30) {
	boltType = kBoltCorrosion;
}

int FistSprite::Rusted::texOffset() {
	return 30;
}

watabou::noosa::particles::Emitter* FistSprite::Rusted::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( CorrosionParticle.MISSILE, 0.06f ); -- unported.
	return emitter;
}

int FistSprite::Rusted::blood() {
	return 0xFF7F7F7F;
}

// Java: public static class Bright (:238-262)
FistSprite::Bright::Bright() : FistSprite(40) {
	boltType = kBoltRainbow;
}

// Java: @Override public void zap(int cell) (:247-255)
void FistSprite::Bright::zap(int cell) {
	// Java: super.zap(cell, null); -- CharSprite's overload.
	CharSprite::zap(cell, nullptr);
	// Java: ((YogFist)ch).onZapComplete();
	//       parent.add(new Beam.LightRay(center(),
	//           DungeonTilemap.raisedTileCenterToWorld(cell)));
	//       Sample.INSTANCE.play( Assets.Sounds.RAY );
	// The YogFist downcast, Beam and Sample are unported.
}

int FistSprite::Bright::texOffset() {
	return 40;
}

watabou::noosa::particles::Emitter* FistSprite::Bright::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( SparkParticle.STATIC, 0.06f ); -- unported.
	return emitter;
}

int FistSprite::Bright::blood() {
	return 0xFFFFFFFF;
}

// Java: public static class Dark (:264-288)
FistSprite::Dark::Dark() : FistSprite(50) {
	boltType = kBoltShadow;
}

int FistSprite::Dark::texOffset() {
	return 50;
}

watabou::noosa::particles::Emitter* FistSprite::Dark::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( ShadowParticle.MISSILE, 0.06f ); -- unported.
	return emitter;
}

int FistSprite::Dark::blood() {
	return 0xFF4A2F53;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
