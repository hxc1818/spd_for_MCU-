// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ScorpioSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/ScorpioSprite.java (99 lines): the scorpio's
// animation set, its melee/ranged attack split and the ScorpioShot item its
// missile carries.
//
// PORTED: the constructor's animation table, blood(), attack()'s adjacency
// split (Level::adjacent) with cellToAttack, onComplete()'s zap branch (it
// recycles a MissileSprite and resets it with a ScorpioShot and the
// ch.onAttackComplete() callback), and the nested ScorpioShot item.
// REPRESENTATION: texture( Assets.Sprites.SCORPIO ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 17x17 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's inner (non-static) ScorpioShot has an implicit outer reference it
//     never uses, so the port nests it as a plain nested class.
//   * Java's `parent.recycle(MissileSprite.class)` has no Class filter in the
//     port (Group::recycle()); MissileSprite::obtain() owns that -fno-rtti seam.
//   * ScorpioShot links its Java binary name onto Item::isInstanceOf so
//     MissileSprite's class-keyed tables can recognise it without RTTI.
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class ScorpioSprite : public MobSprite {
public:
	// Java: public ScorpioSprite() (:34-56).
	ScorpioSprite();

	// Java: @Override public int blood() (:58-61). SHADOW.
	int blood();

	// Java: @Override public void attack( int cell ) (:63-75). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:77-92).
	void onComplete(Animation& anim) override;

	// Java: public class ScorpioShot extends Item (:94-98).
	class ScorpioShot;

private:
	// Java: private int cellToAttack; (:32)
	int cellToAttack = 0;
};

// Java: public class ScorpioShot extends Item (:94-98). The Java instance
// initializer sets image = ItemSpriteSheet.FISHING_SPEAR.
class ScorpioSprite::ScorpioShot : public items::Item {
public:
	ScorpioShot();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// The JVM binary name (outer$inner), shared with MissileSprite's
	// class-keyed lookup. Java's getClass().getName() equivalent.
	static const char* className();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
