// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ElementalSprite.
// See ElementalSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/RainbowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// -fno-rtti `ch instanceof Elemental` (the SummonElemental rule): every
// Elemental subclass's binary name starts with the Elemental class name,
// followed by end-of-name or '$'.
bool isElemental(const Char& ch) {
	const char* const prefix =
	    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental";
	const size_t len = std::strlen(prefix);
	if (std::strncmp(ch.javaClassName(), prefix, len) != 0) {
		return false;
	}
	const char next = ch.javaClassName()[len];
	return next == '\0' || next == '$';
}

// Java's `(Elemental) ch`: a null char NPEs, a non-Elemental is a
// ClassCastException.
mobs::Elemental* asElemental(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	if (!isElemental(*ch)) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not an Elemental (Java's cast would throw)", where,
		    ch->javaClassName());
	}
	return static_cast<mobs::Elemental*>(ch);
}

// Java's anonymous Callback in zap(): ((Elemental)ch).onZapComplete().
class ElementalZapCallback : public watabou::utils::Callback {
public:
	explicit ElementalZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		asElemental(ch_, "ElementalSprite zap callback")->onZapComplete();
	}

private:
	Char* ch_;
};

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

// Java: @Override public void zap(int cell) (:93-107)
void ElementalSprite::zap(int cell) {
	CharSprite::zap(cell);

	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "ElementalSprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, ElementalSprite.java:111)");
	}
	// Java: MagicMissile.boltFromChar( parent, boltType, this, cell, callback );
	effects::MagicMissile::boltFromChar(
	    *parent, boltType, this, cell,
	    spd::makeRef<ElementalZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.ZAP );
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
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
	boltType = effects::MagicMissile::FIRE;
}

int ElementalSprite::Fire::texOffset() {
	return 0;
}

watabou::noosa::particles::Emitter* ElementalSprite::Fire::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	if (emitter != nullptr) {
		// Java: emitter.pour( FlameParticle.FACTORY, 0.06f );
		emitter->pour(effects::particles::FlameParticle::FACTORY, 0.06f);
	}
	return emitter;
}

int ElementalSprite::Fire::blood() {
	return 0xFFFFBB33;
}

// Java: public static class NewbornFire (:144-169)
ElementalSprite::NewbornFire::NewbornFire() : ElementalSprite(14) {
	boltType = effects::MagicMissile::ELMO;
}

int ElementalSprite::NewbornFire::texOffset() {
	return 14;
}

watabou::noosa::particles::Emitter*
ElementalSprite::NewbornFire::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	if (emitter != nullptr) {
		// Java: emitter.pour( ElmoParticle.FACTORY, 0.06f );
		emitter->pour(effects::particles::ElmoParticle::FACTORY, 0.06f);
	}
	return emitter;
}

int ElementalSprite::NewbornFire::blood() {
	return 0xFF85FFC8;
}

// Java: public static class Frost (:171-196)
ElementalSprite::Frost::Frost() : ElementalSprite(28) {
	boltType = effects::MagicMissile::FROST;
}

int ElementalSprite::Frost::texOffset() {
	return 28;
}

watabou::noosa::particles::Emitter* ElementalSprite::Frost::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	if (emitter != nullptr) {
		// Java: emitter.pour( MagicMissile.MagicParticle.FACTORY, 0.06f );
		emitter->pour(effects::MagicMissile::MagicParticle::FACTORY, 0.06f);
	}
	return emitter;
}

int ElementalSprite::Frost::blood() {
	return 0xFF8EE3FF;
}

// Java: public static class Shock (:198-227)
ElementalSprite::Shock::Shock() : ElementalSprite(42) {}

// Java: @Override public void zap(int cell) (:203-212) -- a different bolt.
void ElementalSprite::Shock::zap(int cell) {
	// Java: super.zap(cell, null); -- CharSprite's overload.
	CharSprite::zap(cell, nullptr);
	// Java: ((Elemental)ch).onZapComplete();
	asElemental(ch, "ShockElementalSprite::zap")->onZapComplete();
	if (parent != nullptr) {
		// Java: parent.add( new Beam.LightRay(center(),
		//     DungeonTilemap.raisedTileCenterToWorld(cell)) );
		parent->add(spd::makeRef<effects::Beam::LightRay>(
		    center(), tiles::DungeonTilemap::raisedTileCenterToWorld(cell)));
	}
	// Java: Sample.INSTANCE.play( Assets.Sounds.RAY );
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
}

int ElementalSprite::Shock::texOffset() {
	return 42;
}

watabou::noosa::particles::Emitter* ElementalSprite::Shock::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	if (emitter != nullptr) {
		// Java: emitter.pour( SparkParticle.STATIC, 0.06f );
		emitter->pour(effects::particles::SparkParticle::STATIC, 0.06f);
	}
	return emitter;
}

int ElementalSprite::Shock::blood() {
	return 0xFFFFFF85;
}

// Java: public static class Chaos (:229-255)
ElementalSprite::Chaos::Chaos() : ElementalSprite(56) {}

// Java: @Override public void zap(int cell) (:234-239)
void ElementalSprite::Chaos::zap(int cell) {
	// Java: zap(cell, null); // effectively super.super.zap
	CharSprite::zap(cell, nullptr);
	// relies on cursed wand for effects
	// Java: ((Elemental)ch).onZapComplete();
	asElemental(ch, "ChaosElementalSprite::zap")->onZapComplete();
}

int ElementalSprite::Chaos::texOffset() {
	return 56;
}

watabou::noosa::particles::Emitter* ElementalSprite::Chaos::createEmitter() {
	watabou::noosa::particles::Emitter* emitter = CharSprite::emitter();
	if (emitter != nullptr) {
		// Java: emitter.pour( RainbowParticle.BURST, 0.025f );
		emitter->pour(effects::particles::RainbowParticle::BURST, 0.025f);
	}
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
