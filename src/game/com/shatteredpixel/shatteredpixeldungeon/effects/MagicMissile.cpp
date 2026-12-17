// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects
// .MagicMissile. See MagicMissile.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BloodParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/CorrosionParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PoisonParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/RainbowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Actor;
using actors::Char;
using tiles::DungeonTilemap;
using watabou::noosa::Game;
using watabou::noosa::Gizmo;
using watabou::noosa::Visual;
using watabou::noosa::particles::Emitter;
using watabou::noosa::particles::PixelParticle;
using watabou::utils::Callback;
using watabou::utils::ColorMath;
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

// Java's `(Particle)emitter.recycle( Particle.class )`, with the port's
// reflection-free recycle: reuse a dead child, or create and add one. Local to
// this file; the contract is the one Speck.h documents.
template <class P>
P& obtain(Emitter& emitter) {
	spd::Ref<Gizmo> member = emitter.recycle();
	if (member) {
		return *static_cast<P*>(member.get());
	}
	spd::Ref<P> fresh = spd::makeRef<P>();
	emitter.add(fresh);
	return *fresh;
}

class MagicParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::MagicParticle>(emitter).reset(x, y);
	}
	bool lightMode() const override { return true; }
};

class MagicParticleAttractingFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::MagicParticle>(emitter).resetAttract(x, y);
	}
	bool lightMode() const override { return true; }
};

class EarthParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::EarthParticle>(emitter).reset(x, y);
	}
};

class EarthParticleBurstFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::EarthParticle>(emitter).resetBurst(x, y);
	}
};

class EarthParticleAttractFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::EarthParticle>(emitter).resetAttract(x, y);
	}
};

// The four shaman flavours differ only in colour and light mode.
class ShamanParticleFactory : public Emitter::Factory {
public:
	ShamanParticleFactory(int start, int end, bool light)
	    : start_(start), end_(end), light_(light) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::ShamanParticle>(emitter)
		    .reset(x, y, ColorMath::random(start_, end_));
	}

	bool lightMode() const override { return light_; }

private:
	int start_;
	int end_;
	bool light_;
};

class WhiteParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::WhiteParticle>(emitter).reset(x, y);
	}
	bool lightMode() const override { return true; }
};

class WhiteParticleYellowFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::WhiteParticle>(emitter).reset(x, y, 1, 1, 0.25f);
	}
	bool lightMode() const override { return true; }
};

class WhiteParticleWallFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::WhiteParticle>(emitter).resetWall(x, y);
	}
	bool lightMode() const override { return true; }
};

class SlowParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::SlowParticle>(emitter).reset(x, y, emitter);
	}
	bool lightMode() const override { return true; }
};

class ForceParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		obtain<MagicMissile::ForceParticle>(emitter).reset(index, x, y);
	}
	bool lightMode() const override { return true; }
};

class WardParticleFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::WardParticle>(emitter).reset(x, y);
	}
	bool lightMode() const override { return true; }
};

class WardParticleUpFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		obtain<MagicMissile::WardParticle>(emitter).resetUp(x, y);
	}
	bool lightMode() const override { return true; }
};

}  // namespace

// Java: public void reset( int type, int from, int to, Callback callback )
// (:115-121)
void MagicMissile::reset(int type, int from, int to,
                         const spd::Ref<Callback>& callback) {
	reset(type, DungeonTilemap::raisedTileCenterToWorld(from),
	      DungeonTilemap::raisedTileCenterToWorld(to), callback);
}

// Java: public void reset( int type, Visual from, Visual to, Callback callback )
// (:123-129)
void MagicMissile::reset(int type, Visual* from, Visual* to,
                         const spd::Ref<Callback>& callback) {
	reset(type, from->center(), to->center(), callback);
}

// Java: public void reset( int type, Visual from, int to, Callback callback )
// (:131-137)
void MagicMissile::reset(int type, Visual* from, int to,
                         const spd::Ref<Callback>& callback) {
	reset(type, from->center(), DungeonTilemap::raisedTileCenterToWorld(to),
	      callback);
}

// Java: public void reset( int type, PointF from, PointF to,
//                          Callback callback ) (:139-233)
void MagicMissile::reset(int type, PointF from, PointF to,
                         const spd::Ref<Callback>& callback) {
	this->callback = callback;

	this->to = to;

	x = from.x;
	y = from.y;
	width = 0;
	height = 0;

	PointF d = PointF::diff(to, from);
	PointF speed = PointF(d).normalize().scale(SPEED);
	sx = speed.x;
	sy = speed.y;
	time = d.length() / SPEED;

	// for now all specks share the same size and volume, this can easily be
	// customized later if needed
	if (type >= SPECK) {
		size(10);
		pour(Speck::factory(type - SPECK), 0.02f);
		revive();
		return;
	}

	switch (type) {
	case MAGIC_MISSILE:
	default:
		size(4);
		pour(WhiteParticle::FACTORY, 0.01f);
		break;
	case FROST:
		pour(MagicParticle::FACTORY, 0.01f);
		break;
	case FIRE:
		size(4);
		pour(particles::FlameParticle::FACTORY, 0.01f);
		break;
	case CORROSION:
		size(3);
		pour(particles::CorrosionParticle::MISSILE, 0.01f);
		break;
	case FOLIAGE:
		size(4);
		pour(particles::LeafParticle::GENERAL, 0.01f);
		break;
	case FORCE:
		pour(SlowParticle::FACTORY, 0.01f);
		break;
	case BEACON:
		pour(ForceParticle::FACTORY, 0.01f);
		break;
	case SHADOW:
		size(4);
		pour(particles::ShadowParticle::MISSILE, 0.01f);
		break;
	case RAINBOW:
		size(4);
		pour(particles::RainbowParticle::BURST, 0.01f);
		break;
	case EARTH:
		size(4);
		pour(EarthParticle::FACTORY, 0.01f);
		break;
	case WARD:
		size(4);
		pour(WardParticle::FACTORY, 0.01f);
		break;
	case SHAMAN_RED:
		size(2);
		pour(ShamanParticle::RED, 0.01f);
		break;
	case SHAMAN_BLUE:
		size(2);
		pour(ShamanParticle::BLUE, 0.01f);
		break;
	case SHAMAN_PURPLE:
		size(2);
		pour(ShamanParticle::PURPLE, 0.01f);
		break;
	case SHAMAN_ELMO:
		size(2);
		pour(ShamanParticle::ELMO, 0.01f);
		break;
	case ELMO:
		size(5);
		pour(particles::ElmoParticle::FACTORY, 0.01f);
		break;
	case POISON:
		size(3);
		pour(particles::PoisonParticle::MISSILE, 0.01f);
		break;
	case LIGHT_MISSILE:
		size(4);
		pour(WhiteParticle::YELLOW, 0.01f);
		break;

	case MAGIC_MISS_CONE:
		size(10);
		pour(WhiteParticle::FACTORY, 0.03f);
		break;
	case FROST_CONE:
		size(10);
		pour(MagicParticle::FACTORY, 0.03f);
		break;
	case FIRE_CONE:
		size(10);
		pour(particles::FlameParticle::FACTORY, 0.03f);
		break;
	case CORROSION_CONE:
		size(10);
		pour(particles::CorrosionParticle::MISSILE, 0.03f);
		break;
	case FOLIAGE_CONE:
		size(10);
		pour(particles::LeafParticle::GENERAL, 0.03f);
		break;
	case FORCE_CONE:
		size(10);
		pour(SlowParticle::FACTORY, 0.02f);
		break;
	case SHADOW_CONE:
		size(10);
		pour(particles::ShadowParticle::MISSILE, 0.03f);
		break;
	case RAINBOW_CONE:
		size(10);
		pour(particles::RainbowParticle::BURST, 0.03f);
		break;
	case EARTH_CONE:
		size(10);
		pour(EarthParticle::FACTORY, 0.03f);
		break;
	case WARD_CONE:
		size(10);
		pour(WardParticle::FACTORY, 0.03f);
		break;
	case PURPLE_CONE:
		size(10);
		pour(particles::PurpleParticle::MISSILE, 0.03f);
		break;
	case SPARK_CONE:
		size(10);
		pour(particles::SparkParticle::FACTORY, 0.03f);
		break;
	case BLOOD_CONE:
		size(10);
		pour(particles::BloodParticle::FACTORY, 0.03f);
		break;
	case POISON_CONE:
		size(10);
		pour(particles::PoisonParticle::MISSILE, 0.03f);
		break;
	}

	revive();
}

// Java: public void size( float size ) (:235-239)
void MagicMissile::size(float size) {
	x -= size / 2;
	y -= size / 2;
	width = height = size;
}

// Java: public void setSpeed( float newSpeed ) (:241-248)
void MagicMissile::setSpeed(float newSpeed) {
	PointF d = PointF::diff(to, PointF(x, y));
	PointF speed = PointF(d).normalize().scale(newSpeed);
	sx = speed.x;
	sy = speed.y;
	time = d.length() / newSpeed;
}

// Java: public static MagicMissile boltFromChar( Group group, int type,
//     Visual sprite, int to, Callback callback ) (:250-261)
MagicMissile* MagicMissile::boltFromChar(
    watabou::noosa::Group& group, int type, Visual* sprite, int to,
    const spd::Ref<Callback>& callback) {
	// Java: MagicMissile missile = (MagicMissile)group.recycle( MagicMissile.class );
	const spd::Ref<MagicMissile> missile = group.recycle<MagicMissile>();
	Char* ch = Actor::findChar(to);
	if (ch != nullptr && ch->sprite != nullptr) {
		// Java: missile.reset(type, sprite.center(),
		//                        Actor.findChar(to).sprite.destinationCenter(),
		//                        callback);
		missile->reset(type, sprite->center(), ch->sprite->destinationCenter(),
		               callback);
	} else {
		// Headless fallback (no char or no sprite): the tile branch pins the
		// same destination cell. Java would NPE on a null sprite.
		missile->reset(type, sprite, to, callback);
	}
	return missile.get();
}

// Java: @Override protected boolean isFrozen() (:263-266)
bool MagicMissile::isFrozen() const {
	return false;  // cannot be frozen
}

// Java: @Override public void update() (:268-279)
void MagicMissile::update() {
	Emitter::update();
	if (on) {
		float d = Game::elapsed;
		x += sx * d;
		y += sy * d;
		if ((time -= d) <= 0) {
			on = false;
			if (callback != nullptr) callback->call();
		}
	}
}

// --- nested particle classes ----------------------------------------------

// Java: public static class MagicParticle extends PixelParticle (:281-348)
Emitter::Factory* MagicMissile::MagicParticle::FACTORY =
    new MagicParticleFactory();
Emitter::Factory* MagicMissile::MagicParticle::ATTRACTING =
    new MagicParticleAttractingFactory();

// Java: public MagicParticle() (:305-314)
MagicMissile::MagicParticle::MagicParticle() {
	color(0x88CCFF);
	lifespan = 0.5f;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-10, +10);
	const float roll2 = Random::Float(-10, +10);
	speed.set(roll1, roll2);
}

// Java: public void reset( float x, float y ) (:319-326)
void MagicMissile::MagicParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
}

// Java: public void resetAttract( float x, float y) (:328-338)
void MagicMissile::MagicParticle::resetAttract(float x, float y) {
	revive();

	left = lifespan;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(PointF::PI2);
	const float roll4 = Random::Float(16, 32);
	speed.polar(roll3, roll4);
	this->x = x - speed.x * lifespan;
	this->y = y - speed.y * lifespan;
}

// Java: @Override public void update() (:340-347)
void MagicMissile::MagicParticle::update() {
	PixelParticle::update();
	// alpha: 1 -> 0; size: 1 -> 4
	size(4 - (am = left / lifespan) * 3);
}

// Java: public static class EarthParticle extends PixelParticle.Shrinking
// (:350-432)
Emitter::Factory* MagicMissile::EarthParticle::FACTORY =
    new EarthParticleFactory();
Emitter::Factory* MagicMissile::EarthParticle::BURST =
    new EarthParticleBurstFactory();
Emitter::Factory* MagicMissile::EarthParticle::ATTRACT =
    new EarthParticleAttractFactory();

// Java: public EarthParticle() (:373-381)
MagicMissile::EarthParticle::EarthParticle() {
	lifespan = 0.5f;

	acc.set(0, +40);
}

// Java: public void reset( float x, float y ) (:387-405)
void MagicMissile::EarthParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
	size_ = 4;

	if (Random::Int(10) == 0) {
		color(ColorMath::random(0xFFF266, 0x80771A));
	} else {
		color(ColorMath::random(0x805500, 0x332500));
	}

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-10, +10);
	const float roll2 = Random::Float(-10, +10);
	speed.set(roll1, roll2);
}

// Java: public void resetBurst( float x, float y ) (:407-413)
void MagicMissile::EarthParticle::resetBurst(float x, float y) {
	reset(x, y);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll5 = Random::Float(PointF::PI2);
	const float roll6 = Random::Float(40, 60);
	speed.polar(roll5, roll6);
}

// Java: public void resetAttract( float x, float y) (:415-424)
void MagicMissile::EarthParticle::resetAttract(float x, float y) {
	reset(x, y);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll7 = Random::Float(PointF::PI2);
	const float roll8 = Random::Float(24, 32);
	speed.polar(roll7, roll8);

	this->x = x - speed.x * lifespan;
	this->y = y - speed.y * lifespan;

	acc.set(0, 0);
}

// Java: public static class ShamanParticle extends EarthParticle (:434-505)
Emitter::Factory* MagicMissile::ShamanParticle::RED =
    new ShamanParticleFactory(0xFF4D4D, 0x801A1A, false);
Emitter::Factory* MagicMissile::ShamanParticle::BLUE =
    new ShamanParticleFactory(0x6699FF, 0x1A3C80, false);
Emitter::Factory* MagicMissile::ShamanParticle::PURPLE =
    new ShamanParticleFactory(0xBB33FF, 0x5E1A80, false);
Emitter::Factory* MagicMissile::ShamanParticle::ELMO =
    new ShamanParticleFactory(0x66EE99, 0x22EE66, true);

// Java: public ShamanParticle() (:470-474)
MagicMissile::ShamanParticle::ShamanParticle() {
	lifespan = 0.6f;
	acc.set(0, 0);
}

// Java: public void reset( float x, float y, int endColor ) (:475-485)
void MagicMissile::ShamanParticle::reset(float x, float y, int endColor) {
	EarthParticle::reset(x, y);

	size(1);

	this->endColor = endColor;
	startColor = ColorMath::random(0x805500, 0x332500);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-10, +10);
	const float roll2 = Random::Float(-10, +10);
	speed.set(roll1, roll2);
}

// Java: @Override public void update() (:487-491)
void MagicMissile::ShamanParticle::update() {
	EarthParticle::update();
	color(ColorMath::interpolate(endColor, startColor, (left / lifespan)));
}

// Java: public static class WhiteParticle extends PixelParticle (:507-563)
Emitter::Factory* MagicMissile::WhiteParticle::FACTORY =
    new WhiteParticleFactory();
Emitter::Factory* MagicMissile::WhiteParticle::YELLOW =
    new WhiteParticleYellowFactory();
Emitter::Factory* MagicMissile::WhiteParticle::WALL =
    new WhiteParticleWallFactory();

// Java: public WhiteParticle() (:542-548)
MagicMissile::WhiteParticle::WhiteParticle() {
	lifespan = 0.4f;

	am = 0.5f;
}

// Java: public void reset( float x, float y ) (:550-558)
void MagicMissile::WhiteParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
	hardlight(1, 1, 1);
}

// Java: public void reset( float x, float y, float r, float g, float b )
// (:560-563)
void MagicMissile::WhiteParticle::reset(float x, float y, float r, float g,
                                        float b) {
	reset(x, y);
	hardlight(r, g, b);
}

// Java: public void resetWall( float x, float y) (:565-573)
void MagicMissile::WhiteParticle::resetWall(float x, float y) {
	reset(x, y);

	left = lifespan = 2.0f;

	this->x = static_cast<float>(std::lround(x / 4)) * 4;
	this->y = static_cast<float>(std::lround(y / 4)) * 4 - 6;
	this->x += static_cast<float>(std::lround(std::fmod(this->y, 16))) / 4.0f - 2;
}

// Java: @Override public void update() (:575-579)
void MagicMissile::WhiteParticle::update() {
	PixelParticle::update();
	// size: 3 -> 0
	size((left / lifespan) * 3);
}

// Java: public static class SlowParticle extends PixelParticle (:565-610)
Emitter::Factory* MagicMissile::SlowParticle::FACTORY =
    new SlowParticleFactory();

// Java: public SlowParticle() (:581-589)
MagicMissile::SlowParticle::SlowParticle() {
	lifespan = 0.6f;

	color(0x664422);
	size(2);
}

// Java: public void reset( float x, float y, Emitter emitter ) (:591-602)
void MagicMissile::SlowParticle::reset(float x, float y, Emitter& emitter) {
	revive();

	this->x = x;
	this->y = y;
	this->emitter = &emitter;

	left = lifespan;

	acc.set(0);
	// Java evaluates the arguments left to right; sequence the draws.
	const float roll9 = Random::Float(-20, +20);
	const float roll10 = Random::Float(-20, +20);
	speed.set(roll9, roll10);
}

// Java: @Override public void update() (:604-609)
void MagicMissile::SlowParticle::update() {
	PixelParticle::update();

	am = left / lifespan;
	acc.set((emitter->x - x) * 10, (emitter->y - y) * 10);
}

// Java: public static class ForceParticle extends PixelParticle.Shrinking
// (:612-639)
Emitter::Factory* MagicMissile::ForceParticle::FACTORY =
    new ForceParticleFactory();

// Java: public void reset( int index, float x, float y ) (:628-635)
void MagicMissile::ForceParticle::reset(int index, float x, float y) {
	PixelParticle::reset(x, y,
	                     ColorMath::interpolate(0xFFCC99, 0xBB4411,
	                                            Random::Float()),
	                     8, 0.5f);

	speed.polar(PointF::PI2 / 8 * index, 12);
	this->x -= speed.x * lifespan;
	this->y -= speed.y * lifespan;
}

// Java: @Override public void update() (:637-641)
void MagicMissile::ForceParticle::update() {
	Shrinking::update();

	am = (1 - left / lifespan) / 2;
}

// Java: public static class WardParticle extends PixelParticle.Shrinking
Emitter::Factory* MagicMissile::WardParticle::FACTORY =
    new WardParticleFactory();
Emitter::Factory* MagicMissile::WardParticle::UP =
    new WardParticleUpFactory();

// Java: public WardParticle() (:665-673)
MagicMissile::WardParticle::WardParticle() {
	lifespan = 0.6f;

	color(0x8822FF);
}

// Java: public void reset( float x, float y ) (:675-684)
void MagicMissile::WardParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
	size_ = 8;
}

// Java: public void resetUp( float x, float y) (:686-691)
void MagicMissile::WardParticle::resetUp(float x, float y) {
	reset(x, y);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll11 = Random::Float(-8, +8);
	const float roll12 = Random::Float(-32, -48);
	speed.set(roll11, roll12);
}

// Java: @Override public void update() (:693-697)
void MagicMissile::WardParticle::update() {
	Shrinking::update();

	am = 1 - left / lifespan;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
