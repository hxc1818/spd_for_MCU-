// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MobSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   MobSprite.java (84 lines)
//
// WHAT THIS IS: the mob half of the sprite foundation. It adds three things to
// CharSprite:
//   * update() derives `sleeping` from the linked Mob's AI state so the sleep
//     emote/animation can follow it (:38-41);
//   * onComplete(Animation) queues a fade-out after the death animation
//     (:43-56);
//   * fall() plays the chasm death: spin, shrink and drop (:58-83).
//
// PORT NOTES
//   * `(Mob)ch` has no RTTI counterpart. The port's hierarchy rule (see
//     Blindweed.cpp, Char::asHero()) is that Hero and Mob are the only direct
//     Char subclasses, so a non-Hero Char is a Mob; a Hero refuses loudly with
//     Java's ClassCastException instead of a silent bad cast.
//   * `sprite instanceof MobSprite` (Char.java:1130) has no RTTI counterpart
//     either: every MobSprite registers its identity in a process-lifetime
//     table from this base constructor, and asMobSprite() answers the exact
//     question. HeroSprite -- the only other direct CharSprite subclass in the
//     port -- never registers, exactly like Java's separate hierarchy.
//   * In the fade/fall tweeners, Java's `parent.erase(this)` is omitted for the
//     FallTweener: erasing the group's last reference from inside
//     Tweener::update would destroy the tweener before its trailing kill()
//     (Java's GC kept it alive). The dead member is skipped by
//     Group::update()/draw(), so behaviour is unchanged.
//   * CharHealthIndicator is unported, so fall() skips the health erase.
//
// NAMESPACE: see CharSprite.h -- Char.h/Mob.h place CharSprite in
// actors::sprites, so MobSprite lives there too.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class MobSprite : public CharSprite {
public:
	MobSprite();
	~MobSprite() override;

	// Port-only: the -fno-rtti stand-in for Java's
	// `sprite instanceof MobSprite` (Char.java:1130). Every MobSprite subclass
	// registers through the base constructor above, so the answer is exact;
	// a null or non-Mob sprite returns null.
	static MobSprite* asMobSprite(CharSprite* sprite);

	// Java: @Override public void update() (:38-41)
	void update() override;

	// Java: @Override public void onComplete(Animation anim) (:43-56).
	// The using keeps CharSprite's Tweener overload visible, like Java.
	// This is the die side: when the die animation completes (once
	// Char::die -> sprite.die() is wired; that is the Char lane's seam) the
	// parent group receives the 3s AlphaTweener that finally killAndErase()s
	// the sprite. The group owns the tweener, exactly like Java's GC did.
	using CharSprite::onComplete;
	void onComplete(Animation& anim) override;

	// Java: public void fall() (:58-83)
	void fall();

private:
	// Java: private static final float FADE_TIME = 3f; (:34)
	static constexpr float FADE_TIME = 3.0f;
	// Java: private static final float FALL_TIME = 1f; (:35)
	static constexpr float FALL_TIME = 1.0f;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
