// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MissileSprite.
// See MissileSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ScorpioSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/tweeners/PosTweener.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java class keys for ANGULAR_SPEEDS (:92-116). The unported classes have no
// C++ counterpart, but their JVM names keep the Java table verbatim; no
// instance of them can exist yet, so those entries never match.
constexpr const char* kDartName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
    "Dart";
// Java's `item instanceof Crossbow` in throwSpeed() (:165-166).
constexpr const char* kCrossbowName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow";
constexpr const char* kThrowingKnifeName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "ThrowingKnife";
constexpr const char* kThrowingSpikeName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "ThrowingSpike";
constexpr const char* kFishingSpearName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "FishingSpear";
constexpr const char* kThrowingSpearName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "ThrowingSpear";
constexpr const char* kKunaiName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai";
constexpr const char* kJavelinName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Javelin";
constexpr const char* kTridentName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Trident";
constexpr const char* kSpiritArrowName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$"
    "SpiritArrow";
constexpr const char* kHolyLanceVfxName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyLance$"
    "HolyLanceVFX";
constexpr const char* kBoulderName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
    "Boulder";
constexpr const char* kHeavyBoomerangName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "HeavyBoomerang";
constexpr const char* kBolasName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Bolas";
constexpr const char* kShurikenName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Shuriken";

struct AngularSpeedEntry {
	const char* className;
	int angularSpeed;
};

// Java's HashMap entries in declaration order. Java's iteration order is
// unspecified, but no key class extends another here, so the first match is
// the same whichever order is used.
const AngularSpeedEntry kAngularSpeeds[] = {
    {kDartName, 0},
    {kThrowingKnifeName, 0},
    {kThrowingSpikeName, 0},
    {kFishingSpearName, 0},
    {kThrowingSpearName, 0},
    {kKunaiName, 0},
    {kJavelinName, 0},
    {kTridentName, 0},
    {kSpiritArrowName, 0},
    {ScorpioSprite::ScorpioShot::className(), 0},
    {kHolyLanceVfxName, 0},
    // 720 is default
    {kBoulderName, 90},
    {kHeavyBoomerangName, 1440},
    {kBolasName, 1440},
    {kShurikenName, 2160},
    {TenguSprite::TenguShuriken::className(), 2160},
};

// Java: Dungeon.level.solid[cell] ? DungeonTilemap.raisedTileCenterToWorld(cell)
//                              : DungeonTilemap.raisedTileCenterToWorld(cell);
// Both branches are identical in Java, and the solid read has no side effect,
// so only the shared world position remains.
watabou::utils::PointF tileCenter(int cell) {
	return tiles::DungeonTilemap::raisedTileCenterToWorld(cell);
}

}  // namespace

// Java: no explicit constructor; the implicit one calls ItemSprite().
MissileSprite::MissileSprite() : ItemSprite() {}

// Java: public void reset( int from, int to, Item item, Callback listener )
// (:56-60)
void MissileSprite::reset(int from, int to, items::Item* item,
                          const spd::Ref<watabou::utils::Callback>& listener) {
	reset(tileCenter(from), tileCenter(to), item, listener);
}

// Java: public void reset( Visual from, int to, Item item, Callback listener )
// (:62-66)
void MissileSprite::reset(watabou::noosa::Visual* from, int to,
                          items::Item* item,
                          const spd::Ref<watabou::utils::Callback>& listener) {
	reset(from->center(), tileCenter(to), item, listener);
}

// Java: public void reset( int from, Visual to, Item item, Callback listener )
// (:68-72)
void MissileSprite::reset(int from, watabou::noosa::Visual* to,
                          items::Item* item,
                          const spd::Ref<watabou::utils::Callback>& listener) {
	reset(tileCenter(from), to->center(), item, listener);
}

// Java: public void reset( Visual from, Visual to, Item item, Callback
// listener ) (:74-76)
void MissileSprite::reset(watabou::noosa::Visual* from,
                          watabou::noosa::Visual* to, items::Item* item,
                          const spd::Ref<watabou::utils::Callback>& listener) {
	reset(from->center(), to->center(), item, listener);
}

// Java: public void reset( PointF from, PointF to, Item item, Callback
// listener ) (:78-88)
void MissileSprite::reset(const watabou::utils::PointF& from,
                          const watabou::utils::PointF& to,
                          items::Item* item,
                          const spd::Ref<watabou::utils::Callback>& listener) {
	// Java: revive();
	revive();

	// Java: if (item == null) view(0, null); else view( item );
	if (item == nullptr) {
		view(0, nullptr);
	} else {
		view(item);
	}

	setup(from, to, item, listener);
}

// Java: private void setup( PointF from, PointF to, Item item, Callback
// listener ) (:119-178)
void MissileSprite::setup(
    const watabou::utils::PointF& fromArg,
    const watabou::utils::PointF& toArg, items::Item* item,
    const spd::Ref<watabou::utils::Callback>& listener) {
	originToCenter();

	// adjust points so they work with the center of the missile sprite, not
	// the corner
	watabou::utils::PointF from = fromArg;
	watabou::utils::PointF to = toArg;
	from.x -= widthScaled() / 2;
	to.x -= widthScaled() / 2;
	from.y -= heightScaled() / 2;
	to.y -= heightScaled() / 2;

	callback = listener;

	point(from);

	watabou::utils::PointF d = watabou::utils::PointF::diff(to, from);
	speed.set(d).normalize().scale(SPEED);

	// Java: angularSpeed = DEFAULT_ANGULAR_SPEED; then the map lookup.
	angularSpeed = angularSpeedFor(item);

	// Java: angle = 135 - (float)(Math.atan2( d.x, d.y ) / 3.1415926 * 180);
	angle = 135 - static_cast<float>(std::atan2(d.x, d.y) / 3.1415926 * 180);

	if (d.x >= 0) {
		flipHorizontal = false;
		// Java: updateFrame(); -- a no-op in the software renderer, and
		// Image::updateFrame is private in the port (see Image.cpp).
	} else {
		angularSpeed = -angularSpeed;
		angle += 90;
		flipHorizontal = true;
		// Java: updateFrame();
	}

	// Java: if (item instanceof GnollGeomancer.Boulder) { angle = 0;
	//       flipHorizontal = false; updateFrame(); }
	if (item != nullptr && item->isInstanceOf(kBoulderName)) {
		angle = 0;
		flipHorizontal = false;
	}

	const float throwSpd = throwSpeed(item);

	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "MissileSprite::setup(): parent is null (Java NPE'd at "
		    "parent.add, MissileSprite.java:177)");
	}

	// Java: PosTweener tweener = new PosTweener( this, to, d.length() / speed );
	//       tweener.listener = this; parent.add( tweener );
	const spd::Ref<watabou::noosa::tweeners::PosTweener> tweener =
	    spd::makeRef<watabou::noosa::tweeners::PosTweener>(this, to,
	                                                      d.length() / throwSpd);
	tweener->listener = this;
	parent->add(tweener);
}

// Java: the tail of setup() (:163-173). Java's local `speed` shadows the
// Visual field; `throwSpeed` is the port's name.
float MissileSprite::throwSpeed(const items::Item* item) {
	float throwSpd = SPEED;
	if (item != nullptr && item->isInstanceOf(kDartName)) {
		// Java: if (item instanceof Dart
		//       && (Dungeon.hero.belongings.weapon() instanceof Crossbow
		//       || Dungeon.hero.belongings.secondWep() instanceof Crossbow))
		//           speed *= 3f;
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "MissileSprite::throwSpeed: Dungeon.hero is null (Java "
			    "NPE'd at Dungeon.hero.belongings, MissileSprite.java:165)");
		}
		const auto weapon = Dungeon::hero->belongings.weapon();
		const auto second = Dungeon::hero->belongings.secondWep();
		if ((weapon != nullptr && weapon->isInstanceOf(kCrossbowName)) ||
		    (second != nullptr && second->isInstanceOf(kCrossbowName))) {
			throwSpd *= 3.0f;
		}
	} else if (item != nullptr &&
	           (item->isInstanceOf(kSpiritArrowName) ||
	            item->isInstanceOf(ScorpioSprite::ScorpioShot::className()) ||
	            item->isInstanceOf(TenguSprite::TenguShuriken::className()))) {
		throwSpd *= 1.5f;
	}
	return throwSpd;
}

// Java: @Override public void onComplete( Tweener tweener ) (:180-186)
void MissileSprite::onComplete(watabou::noosa::tweeners::Tweener* tweener) {
	(void)tweener;
	kill();
	if (callback != nullptr) {
		callback->call();
	}
}

// Java: private static final HashMap<Class<? extends Item>, Integer>
// ANGULAR_SPEEDS (:92-116), read through the -fno-rtti isInstanceOf seam.
// A null item is Java's NullPointerException at item.getClass().
int MissileSprite::angularSpeedFor(const items::Item* item) {
	if (item == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "MissileSprite::angularSpeedFor(): item is null (Java NPE'd at "
		    "item.getClass(), MissileSprite.java:138)");
	}
	for (const AngularSpeedEntry& entry : kAngularSpeeds) {
		if (item->isInstanceOf(entry.className)) {
			return entry.angularSpeed;
		}
	}
	return DEFAULT_ANGULAR_SPEED;
}

// Java: (MissileSprite)parent.recycle( MissileSprite.class ). Group::recycle()
// has no Class filter in the port, so this is the same -fno-rtti seam
// MagicMissile::boltFromChar documents: the pool is assumed homogeneous.
MissileSprite& MissileSprite::obtain(watabou::noosa::Group& group) {
	const spd::Ref<watabou::noosa::Gizmo> member = group.recycle();
	if (member) {
		return *static_cast<MissileSprite*>(member.get());
	}
	const spd::Ref<MissileSprite> fresh = spd::makeRef<MissileSprite>();
	group.add(fresh);
	return *fresh;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
