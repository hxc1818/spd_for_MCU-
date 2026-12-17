// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.MagicMissile
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   MagicMissile.java
//
// WHAT THIS IS: the travelling magic bolt. It is an Emitter with a spawn
// window of zero size that moves from a start point to an end point at SPEED,
// pouring the particle flavour selected by `type` (each type maps onto a
// particle factory), and fires a callback when it arrives.
//
// PORT NOTES
//   * The nested particle classes are all ported, including their anonymous
//     factories (as singleton factory pointers, the same representation
//     BlastParticle.h documents).
//   * `isFrozen()` overrides Emitter.isFrozen() in Java. The port's
//     Emitter::isFrozen is not virtual (Emitter.h), so this is a SHADOW, not
//     an override: calls through a MagicMissile* see the override, calls
//     through an Emitter* (including Emitter::update's own isFrozen() call)
//     do not. Documented like DungeonTilemap::overlapsPoint, since Emitter is
//     outside this wave's ownership.
//   * boltFromChar() recycles through Group::recycle<MagicMissile>() (the
//     reflection-free typed path, see Group.h) and uses
//     CharSprite::destinationCenter() when the target has a sprite. With the
//     headless null sprite it falls back to the tile branch (Java NPE'd).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class MagicMissile : public watabou::noosa::particles::Emitter {
public:
	// missile types
	static constexpr int MAGIC_MISSILE = 0;
	static constexpr int FROST = 1;
	static constexpr int FIRE = 2;
	static constexpr int CORROSION = 3;
	static constexpr int FOLIAGE = 4;
	static constexpr int FORCE = 5;
	static constexpr int BEACON = 6;
	static constexpr int SHADOW = 7;
	static constexpr int RAINBOW = 8;
	static constexpr int EARTH = 9;
	static constexpr int WARD = 10;
	static constexpr int SHAMAN_RED = 11;
	static constexpr int SHAMAN_BLUE = 12;
	static constexpr int SHAMAN_PURPLE = 13;
	static constexpr int SHAMAN_ELMO = 14;
	static constexpr int ELMO = 15;
	static constexpr int POISON = 16;
	static constexpr int LIGHT_MISSILE = 17;

	static constexpr int MAGIC_MISS_CONE = 100;
	static constexpr int FROST_CONE = 101;
	static constexpr int FIRE_CONE = 102;
	static constexpr int CORROSION_CONE = 103;
	static constexpr int FOLIAGE_CONE = 104;
	static constexpr int FORCE_CONE = 105;
	static constexpr int SHADOW_CONE = 107;
	static constexpr int RAINBOW_CONE = 108;
	static constexpr int EARTH_CONE = 109;
	static constexpr int WARD_CONE = 110;
	static constexpr int PURPLE_CONE = 111;
	static constexpr int SPARK_CONE = 112;
	static constexpr int BLOOD_CONE = 113;
	static constexpr int POISON_CONE = 114;

	// use SPECK + the constant of the Speck you want, e.g.
	// MagicMissile.SPECK + Speck.TOXIC
	static constexpr int SPECK = 1000;

	// Java: public void reset( int type, int from, int to,
	//                          Callback callback ) (:115-121)
	void reset(int type, int from, int to,
	           const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void reset( int type, Visual from, Visual to,
	//                          Callback callback ) (:123-129)
	void reset(int type, watabou::noosa::Visual* from,
	           watabou::noosa::Visual* to,
	           const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void reset( int type, Visual from, int to,
	//                          Callback callback ) (:131-137)
	void reset(int type, watabou::noosa::Visual* from, int to,
	           const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void reset( int type, PointF from, PointF to,
	//                          Callback callback ) (:139-233)
	void reset(int type, watabou::utils::PointF from,
	           watabou::utils::PointF to,
	           const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void size( float size ) (:235-239)
	void size(float size);

	// Java: public void setSpeed( float newSpeed ) (:241-248)
	void setSpeed(float newSpeed);

	// Java: public static MagicMissile boltFromChar( Group group, int type,
	//     Visual sprite, int to, Callback callback ) (:250-261)
	static MagicMissile* boltFromChar(watabou::noosa::Group& group, int type,
	                                  watabou::noosa::Visual* sprite, int to,
	                                  const spd::Ref<watabou::utils::Callback>& callback);

	// Java: @Override protected boolean isFrozen() (:263-266)
	// SHADOW of the non-virtual Emitter::isFrozen (see the header note).
	bool isFrozen() const;

	// Java: @Override public void update() (:268-279)
	void update() override;

	// --- nested particle classes (:281-608) -------------------------------
	class MagicParticle;
	class EarthParticle;
	class ShamanParticle;
	class WhiteParticle;
	class SlowParticle;
	class ForceParticle;
	class WardParticle;

private:
	// Java: private static final float SPEED = 200f; (:27)
	static constexpr float SPEED = 200.0f;

	// Java: private Callback callback; (:29)
	spd::Ref<watabou::utils::Callback> callback;

	// Java: private PointF to; (:31)
	watabou::utils::PointF to;

	// Java: private float sx; private float sy; private float time; (:33-35)
	float sx = 0;
	float sy = 0;
	float time = 0;
};

// Java: public static class MagicParticle extends PixelParticle (:281-348)
class MagicMissile::MagicParticle
    : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:283-292)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory ATTRACTING (:294-303)
	static watabou::noosa::particles::Emitter::Factory* ATTRACTING;

	MagicParticle();

	// Java: public void reset( float x, float y ) (:319-326)
	void reset(float x, float y);
	// Java: public void resetAttract( float x, float y) (:328-338)
	void resetAttract(float x, float y);

	void update() override;
};

// Java: public static class EarthParticle extends PixelParticle.Shrinking
// (:350-432)
class MagicMissile::EarthParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:352-357)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory BURST (:359-364)
	static watabou::noosa::particles::Emitter::Factory* BURST;
	// Java: public static final Emitter.Factory ATTRACT (:366-371)
	static watabou::noosa::particles::Emitter::Factory* ATTRACT;

	EarthParticle();

	// Java: public void reset( float x, float y ) (:387-405)
	void reset(float x, float y);
	// Java: public void resetBurst( float x, float y ) (:407-413)
	void resetBurst(float x, float y);
	// Java: public void resetAttract( float x, float y) (:415-424)
	void resetAttract(float x, float y);
};

// Java: public static class ShamanParticle extends EarthParticle (:434-505)
class MagicMissile::ShamanParticle : public MagicMissile::EarthParticle {
public:
	// Java: public static final Emitter.Factory RED (:436-441)
	static watabou::noosa::particles::Emitter::Factory* RED;
	// Java: public static final Emitter.Factory BLUE (:443-448)
	static watabou::noosa::particles::Emitter::Factory* BLUE;
	// Java: public static final Emitter.Factory PURPLE (:450-455)
	static watabou::noosa::particles::Emitter::Factory* PURPLE;
	// Java: public static final Emitter.Factory ELMO (:457-465)
	static watabou::noosa::particles::Emitter::Factory* ELMO;

	ShamanParticle();

	// Java: public void reset( float x, float y, int endColor ) (:475-485)
	void reset(float x, float y, int endColor);

	void update() override;

private:
	// Java: int startColor; int endColor; (:467-468)
	int startColor = 0;
	int endColor = 0;
};

// Java: public static class WhiteParticle extends PixelParticle (:507-563)
class MagicMissile::WhiteParticle
    : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:509-518)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory YELLOW (:520-529)
	static watabou::noosa::particles::Emitter::Factory* YELLOW;
	// Java: public static final Emitter.Factory WALL (:531-540)
	static watabou::noosa::particles::Emitter::Factory* WALL;

	WhiteParticle();

	// Java: public void reset( float x, float y ) (:550-558)
	void reset(float x, float y);
	// Java: public void reset( float x, float y, float r, float g, float b )
	// (:560-563)
	void reset(float x, float y, float r, float g, float b);
	// Java: public void resetWall( float x, float y) (:565-573)
	void resetWall(float x, float y);

	void update() override;
};

// Java: public static class SlowParticle extends PixelParticle (:565-610)
class MagicMissile::SlowParticle
    : public watabou::noosa::particles::PixelParticle {
public:
	// Java: public static final Emitter.Factory FACTORY (:569-579)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	SlowParticle();

	// Java: public void reset( float x, float y, Emitter emitter )
	// (:591-602)
	void reset(float x, float y,
	           watabou::noosa::particles::Emitter& emitter);

	void update() override;

private:
	// Java: private Emitter emitter; (:567)
	watabou::noosa::particles::Emitter* emitter = nullptr;
};

// Java: public static class ForceParticle extends PixelParticle.Shrinking
// (:612-639)
class MagicMissile::ForceParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:614-626)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;

	// Java: public void reset( int index, float x, float y ) (:628-635)
	void reset(int index, float x, float y);

	void update() override;
};

// Java: public static class WardParticle extends PixelParticle.Shrinking
// (:641-...)
class MagicMissile::WardParticle
    : public watabou::noosa::particles::PixelParticle::Shrinking {
public:
	// Java: public static final Emitter.Factory FACTORY (:643-652)
	static watabou::noosa::particles::Emitter::Factory* FACTORY;
	// Java: public static final Emitter.Factory UP (:654-663)
	static watabou::noosa::particles::Emitter::Factory* UP;

	WardParticle();

	// Java: public void reset( float x, float y ) (:675-684)
	void reset(float x, float y);
	// Java: public void resetUp( float x, float y) (:686-691)
	void resetUp(float x, float y);

	void update() override;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
