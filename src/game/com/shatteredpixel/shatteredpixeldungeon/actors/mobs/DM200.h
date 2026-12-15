// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200 (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DM200.java (188 lines)
//
// A big inorganic dwarven machine that vents toxic gas along a line to its
// target, and whose equipment drop gets rarer with every drop.
//
// PORTED IN FULL: the instance initializer (:40-56), damageRoll (:58-61),
// attackSkill (:63-66), drRoll (:68-71), lootChance (:73-78), createLoot
// (:80-88), the ventCooldown save key (:90-104), act (:106-110),
// onZapComplete (:112-115), zap (:117-128), canVent (:130-138) and the
// Hunting state (:140-186). The two dependencies zap needs -- Ballistica and
// ToxicGas -- are ported, so the vent path is real.
//
// GUARDED (unported dependencies, documented at each site in DM200.cpp):
//   * sprites -- CharSprite is NOT ported, so `sprite` is always null. Java's
//     `if (sprite != null && (sprite.visible || enemy.sprite.visible))`
//     (DM200.java:158, :171) is therefore false and only its else branch
//     (call zap() directly) is representable; the sprite branch is documented,
//     never silently dropped.
//   * GameScene.add(Blob) -- the M1 GameScene has no add(Blob); its body is
//     Actor.add(gas) plus a blob sprite (GameScene.java:1147-1152). The
//     scheduler half is reproduced with Actor::add, the sprite half is
//     rendering-only (see DM200.cpp).
//
// DM201 extends this class; its unported CorrosiveGas/MetalShard pieces are
// guarded in DM201.h/.cpp.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DM200 : public Mob {
public:
	DM200();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:58-61)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:63-66)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:68-71)
	int32_t drRoll() override;

	// Java: @Override public float lootChance() (:73-78)
	float lootChance() override;

	// Java: public Item createLoot() (:80-88)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:94-98)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:100-104)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override protected boolean act() (:106-110)
	bool act() override;

	// Java: public void onZapComplete() (:112-115) -- called by the sprite
	// animation callback, which is unported; public in Java, so it stays
	// callable.
	void onZapComplete();

	// Java: private int ventCooldown = 0; (:90). Private in Java; public here
	// because the unit test must set and read it (compare Guard::chainsUsed).
	int32_t ventCooldown = 0;

	// Java: protected boolean canVent(int target) (:130-138). Protected in
	// Java; public here so the test can call it directly. Virtual because
	// DM201 overrides it to false.
	virtual bool canVent(int target);

	// Java: private class Hunting extends Mob.Hunting (:140-186). Private in
	// Java; public here so the test can drive it (compare Guard::Hunting).
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(DM200& dm) : Mob::Hunting(dm), dm_(dm) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		// mob_ is already the Mob& base; DM200& is kept to reach canVent/zap
		// without a cast.
		DM200& dm_;
	};

private:
	// Java: private void zap() (:117-128)
	void zap();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
