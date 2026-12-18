// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MissileSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/MissileSprite.java (187 lines): the flying-item
// sprite. It is an ItemSprite that interpolates from a source point to a
// destination over a PosTweener, spins at a per-item angular speed, and fires
// a callback when it arrives.
//
// PORTED: SPEED, the reset() overload family (cell/visual/point sources), the
// revive + view + setup sequence, setup()'s origin-to-centre adjustment, the
// speed vector, the angle/flipHorizontal split, the per-item angular speed
// lookup, the 1.5x speed-up for spirit arrows and the two nested missile items,
// and onComplete()'s kill + callback.
// REPRESENTATION:
//   * Java keys ANGULAR_SPEEDS by Class and tests cls.isAssignableFrom(
//     item.getClass()). The port has -fno-rtti, so the table is keyed by the
//     JVM binary name and matched through Item::isInstanceOf(), the same seam
//     Buff and the item classes use. Entries whose classes are not ported can
//     never match (no instance of them can exist), but the Java table is kept
//     verbatim.
//   * Java's `parent.recycle(MissileSprite.class)` has no Class filter in the
//     port (Group::recycle()), so obtain() is the -fno-rtti seam: it recycles
//     the first dead member as a MissileSprite or creates one, the exact
//     contract MagicMissile::boltFromChar documents.
//   * Java calls updateFrame() after changing angle/flipHorizontal; the
//     software renderer derives the UVs from the frame at draw time and
//     Image::updateFrame() is private in the port, so the call is omitted
//     (behaviourally a no-op, see Image.cpp).
//   * The Dart + Crossbow 3x speed branch reads Dungeon.hero.belongings and
//     the -fno-rtti Crossbow class name, exactly like the Java instanceof
//     chain (a null hero is Java's NPE, refused loudly).
//   * `speed` (the Java local shadowing Visual.speed) is `throwSpeed` here.
// UNPORTED DEPENDENCIES: Assets (item textures), Hero belongings.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public class MissileSprite extends ItemSprite implements
// Tweener.Listener (:50). ItemSprite lives in the sibling sprites namespace;
// from here `sprites::ItemSprite` would resolve to actors::sprites itself, so
// the base is spelled fully qualified.
class MissileSprite
    : public spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
          ItemSprite,
      public watabou::noosa::tweeners::Tweener::Listener {
public:
	MissileSprite();

	// Java (:56-60), (:62-66), (:68-72), (:74-76), (:78-88).
	void reset(int from, int to, items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);
	void reset(watabou::noosa::Visual* from, int to, items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);
	void reset(int from, watabou::noosa::Visual* to, items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);
	void reset(watabou::noosa::Visual* from, watabou::noosa::Visual* to,
	           items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);
	void reset(const watabou::utils::PointF& from,
	           const watabou::utils::PointF& to, items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);

	// Java: @Override public void onComplete( Tweener tweener ) (:180-186).
	void onComplete(watabou::noosa::tweeners::Tweener* tweener) override;

	// Port seam for Java's private `parent.recycle(MissileSprite.class)`:
	// reuses the first dead member or adds a fresh sprite to `group`.
	static MissileSprite& obtain(watabou::noosa::Group& group);

	// Port seam for the private ANGULAR_SPEEDS lookup (:137-142): the angular
	// speed Java's map would assign to `item` (DEFAULT_ANGULAR_SPEED when no
	// entry matches). Public so the table is testable. A null item is refused
	// like Java's item.getClass() NPE.
	static int angularSpeedFor(const items::Item* item);

private:
	// Java: private void setup( PointF from, PointF to, Item item,
	//                           Callback listener ) (:119-178).
	void setup(const watabou::utils::PointF& fromArg,
	           const watabou::utils::PointF& toArg, items::Item* item,
	           const spd::Ref<watabou::utils::Callback>& listener);

	// Java: private static float speedFor(...) -- the local `speed` logic at
	// the end of setup() (:163-173), extracted so the hero-dependent branch
	// has one documented home.
	static float throwSpeed(const items::Item* item);

	// Java: private static final float SPEED = 240f; (:52)
	static constexpr float SPEED = 240.0f;

	// Java: private static final int DEFAULT_ANGULAR_SPEED = 720; (:90)
	static constexpr int DEFAULT_ANGULAR_SPEED = 720;

	// Java: private Callback callback; (:54)
	spd::Ref<watabou::utils::Callback> callback;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
