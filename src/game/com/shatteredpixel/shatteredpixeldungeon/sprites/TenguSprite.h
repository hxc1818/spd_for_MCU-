// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.TenguSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/TenguSprite.java (133 lines): the Tengu boss's
// animation set, its moving/idle handshake, its movement override and the
// TenguShuriken item its ranged attack throws.
//
// PORTED: the constructor's animation table (play(run), isMoving = true),
// play()'s moving gate, move()'s place/play/turnTo/isMoving sequence,
// update()'s paused non-looping frame advance, attack()'s adjacency split
// (MissileSprite + TenguShuriken + ch.onAttackComplete()), onComplete()'s run
// branch and the nested TenguShuriken item.
// REPRESENTATION: texture( Assets.Sprites.TENGU ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 14x16 frame size are exact and only the UVs are placeholders.
//   * Java's synchronized blocks and notifyAll() are dropped: the port is
//     single-threaded, so the bodies keep the state changes only.
//   * Java's `parent.recycle(MissileSprite.class)` has no Class filter in the
//     port (Group::recycle()); MissileSprite::obtain() owns that -fno-rtti seam.
//   * TenguShuriken links its Java binary name onto Item::isInstanceOf so
//     MissileSprite's class-keyed tables can recognise it without RTTI.
// UNPORTED DEPENDENCIES: Assets (texture), GameScene.ripple.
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

class TenguSprite : public MobSprite {
public:
	// Java: public TenguSprite() (:33-56).
	TenguSprite();

	// Java: @Override public void play(Animation anim) (:58-67). SHADOW.
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public void move( int from, int to ) (:69-83). SHADOW.
	void move(int from, int to);

	// Java: @Override public void update() (:85-91).
	void update() override;

	// Java: @Override public void attack( int cell ) (:93-112). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:114-126).
	void onComplete(Animation& anim) override;

	// Java: public static class TenguShuriken extends Item (:128-132).
	class TenguShuriken;
};

// Java: public static class TenguShuriken extends Item (:128-132). The Java
// instance initializer sets image = ItemSpriteSheet.SHURIKEN.
class TenguSprite::TenguShuriken : public items::Item {
public:
	TenguShuriken();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// The JVM binary name (outer$inner), shared with MissileSprite's
	// class-keyed lookup.
	static const char* className();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
