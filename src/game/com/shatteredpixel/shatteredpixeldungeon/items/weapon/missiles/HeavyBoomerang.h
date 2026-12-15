// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.HeavyBoomerang (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/HeavyBoomerang.java (195 lines)
//
// PORTED:
//   * the instance initialiser's data (:38-46): tier = 4, sticky = false,
//     baseUses = 5 and hitSoundPitch = 1f;
//   * max(int) (:48-52): 4*tier + (tier-1)*lvl, with the using-declaration
//     that keeps MissileWeapon::max() visible;
//   * circlingBack (:54) and adjacentAccFactor() (:56-62) / pickupDelay()
//     (:64-68) -- the circling-back branches are real;
//   * rangedHit() (:70-76) / rangedMiss() (:78-82): the durability decrement
//     and the CircleBack append are real (decrementDurability() may itself
//     refuse when a Hero exists, see MissileWeapon);
//   * the nested HeavyBoomerang$CircleBack (:84-193): its initializer,
//     setup/returnPos/activeDepth/cancel, the first four turns of act(), and
//     the exact save keys boomerang/thrown_pos/return_pos/return_depth/
//     return_branch (return_branch optional on restore).
//
// LOUD STUB: CircleBack::act()'s return flight (:125-161). It needs
// MissileSprite, AlphaTweener, a Callback, Dungeon.level.drop, Hero.shoot,
// doPickUp and the sprite/drop plumbing. The method aborts there; the
// depth/branch gate and the 5-turn countdown before it are real.
//
// REPRESENTATION: the Java field `boomerang` is a Ref here. Java's GC kept the
// thrown boomerang alive across turns through the buff; a raw borrow could
// dangle, so the buff owns the reference (the MissileWeapon::parent rule).
// cancel() therefore returns the Ref instead of a bare Java reference.
// Fields that collide with Java methods get the trailing underscore
// (returnPos_ vs returnPos()); the other fields carry it too so setup()'s
// Java parameter names do not shadow them.
//
// ASSETS: image = ItemSpriteSheet.BOOMERANG and
// hitSound = Assets.Sounds.HIT_CRUSH are unported asset constants; image_
// stays 0 and hitSound_ stays empty. hitSoundPitch (1f) is kept.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

class HeavyBoomerang : public MissileWeapon {
public:
	// Java (:38-46): the instance initialiser.
	HeavyBoomerang();

	// Java (:48-52).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:54): package-private in Java, public here so tests can pin
	// pickupDelay()'s two branches.
	bool circlingBack = false;

	// Java (:64-68).
	float pickupDelay() override;

	// Java (:84-193): the return-flight buff. Binary name
	// ...HeavyBoomerang$CircleBack.
	class CircleBack : public actors::buffs::Buff {
	public:
		// Java's instance initializer (:86-88): revivePersists = true.
		CircleBack();

		// Java (:98-105).
		void setup(const spd::Ref<HeavyBoomerang>& boomerang,
		           int32_t thrownPos, int32_t returnPos, int32_t returnDepth,
		           int32_t returnBranch);

		// Java (:107-109).
		int32_t returnPos();

		// Java (:111-114). See the representation note on the return type.
		spd::Ref<MissileWeapon> cancel();

		// Java (:116-118).
		int32_t activeDepth();

		// Java (:120-166). The gate/countdown are real; the return flight is
		// a loud stub -- see the header note.
		bool act() override;

		// Java (:174-192).
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		// -fno-rtti seams (see Item.h).
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		spd::Ref<HeavyBoomerang> boomerang_;
		int32_t thrownPos_ = 0;
		int32_t returnPos_ = 0;
		int32_t returnDepth_ = 0;
		int32_t returnBranch_ = 0;
		int32_t left_ = 0;
	};

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:56-62).
	float adjacentAccFactor(actors::Char* owner,
	                        actors::Char* target) override;

	// Java (:70-76) / (:78-82).
	void rangedHit(actors::Char* enemy, int32_t cell) override;
	void rangedMiss(int32_t cell) override;
};

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
