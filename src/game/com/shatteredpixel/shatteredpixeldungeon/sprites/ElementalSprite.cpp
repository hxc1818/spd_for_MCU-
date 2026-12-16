// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ElementalSprite.
// See ElementalSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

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
// MagicMissile.FIRE/ELMO/FROST/LIGHT/RAINBOW are; only boltType's identity is
// observable and nothing consumes it yet.
constexpr int kBoltFire = 0;
constexpr int kBoltElmo = 1;
constexpr int kBoltFrost = 2;
constexpr int kBoltLight = 3;
constexpr int kBoltRainbow = 4;

}  // namespace

// Java: public ElementalSprite() (:47-55)
ElementalSprite::ElementalSprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.ELEMENTAL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::ELEMENTAL, 12, 14);

	idle_ = headless::animation(10, true, frames, {c + 0, c + 1, c + 2});

	run_ = headless::animation(12, true, frames, {c + 0, c + 1, c + 3});

	attack_ = headless::animation(15, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(15, false, frames,
	                          {c + 7, c + 8, c + 9, c + 10, c + 11, c + 12,
	                           c + 13, c + 12});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:57-65)
void ElementalSprite::link(Char& ch) {
	CharSprite::link(ch);
	if (particles == nullptr) {
		particles = createEmitter();
	}
}

// Java: @Override public void update() (:67-75)
void ElementalSprite::update() {
	MobSprite::update();
	if (particles != nullptr) {
		particles->visible = visible;
	}
}

// Java: @Override public void die() (:77-83)
void ElementalSprite::die() {
	MobSprite::die();
	if (particles != nullptr) {
		particles->on = false;
	}
}

// Java: @Override public void kill() (:85-91)
void ElementalSprite::kill() {
	MobSprite::kill();
	if (particles != nullptr) {
		particles->killAndErase();
	}
}

// Java: public void zap(int cell) (:93-107)
void ElementalSprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar(parent, boltType, this, cell,
	//       callback { ((Elemental)ch).onZapComplete(); });
	//       Sample.INSTANCE.play( Assets.Sounds.ZAP );
	// MagicMissile and Sample are unported.
}

// Java: @Override public void onComplete(Animation anim) (:109-115)
void ElementalSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: public static class Fire (:117-142)
ElementalSprite::Fire::Fire() : ElementalSprite(0) {
	boltType = kBoltFire;
}

int ElementalSprite::Fire::texOffset() {
	return 0;
}

watabou::noosa::particles::Emitter* ElementalSprite::Fire::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( FlameParticle.FACTORY, 0.06f ); -- unported.
	return emitter;
}

int ElementalSprite::Fire::blood() {
	return 0xFFFFBB33;
}

// Java: public static class NewbornFire (:144-169)
ElementalSprite::NewbornFire::NewbornFire() : ElementalSprite(14) {
	boltType = kBoltElmo;
}

int ElementalSprite::NewbornFire::texOffset() {
	return 14;
}

watabou::noosa::particles::Emitter*
ElementalSprite::NewbornFire::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( ElmoParticle.FACTORY, 0.06f ); -- unported.
	return emitter;
}

int ElementalSprite::NewbornFire::blood() {
	return 0xFF85FFC8;
}

// Java: public static class Frost (:171-196)
ElementalSprite::Frost::Frost() : ElementalSprite(28) {
	boltType = kBoltFrost;
}

int ElementalSprite::Frost::texOffset() {
	return 28;
}

watabou::noosa::particles::Emitter* ElementalSprite::Frost::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( MagicMissile.MagicParticle.FACTORY, 0.06f );
	// unported.
	return emitter;
}

int ElementalSprite::Frost::blood() {
	return 0xFF8EE3FF;
}

// Java: public static class Shock (:198-227)
ElementalSprite::Shock::Shock() : ElementalSprite(42) {
	boltType = kBoltLight;
}

// Java: @Override public void zap(int cell) (:203-212) -- a different bolt.
void ElementalSprite::Shock::zap(int cell) {
	// Java: super.zap(cell, null); -- CharSprite's overload.
	CharSprite::zap(cell, nullptr);
	// Java: ((Elemental)ch).onZapComplete();
	//       parent.add(new Beam.LightRay(center(),
	//           DungeonTilemap.raisedTileCenterToWorld(cell)));
	//       Sample.INSTANCE.play( Assets.Sounds.RAY );
	// The Elemental downcast, Beam and Sample are unported.
}

int ElementalSprite::Shock::texOffset() {
	return 42;
}

watabou::noosa::particles::Emitter* ElementalSprite::Shock::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( SparkParticle.STATIC, 0.06f ); -- unported.
	return emitter;
}

int ElementalSprite::Shock::blood() {
	return 0xFFFFFF85;
}

// Java: public static class Chaos (:229-255)
ElementalSprite::Chaos::Chaos() : ElementalSprite(56) {
	boltType = kBoltRainbow;
}

// Java: @Override public void zap(int cell) (:234-239)
void ElementalSprite::Chaos::zap(int cell) {
	// Java: zap(cell, null); // effectively super.super.zap
	CharSprite::zap(cell, nullptr);
	// Java: ((Elemental)ch).onZapComplete(); -- unported downcast.
}

int ElementalSprite::Chaos::texOffset() {
	return 56;
}

watabou::noosa::particles::Emitter* ElementalSprite::Chaos::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	// Java: emitter.pour( RainbowParticle.BURST, 0.025f ); -- unported.
	return emitter;
}

int ElementalSprite::Chaos::blood() {
	return 0xFFE3E3E3;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
