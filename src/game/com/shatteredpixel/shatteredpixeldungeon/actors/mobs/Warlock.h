// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Warlock.java (153 lines)
//
// A ranged caster mob. It attacks in melee when the target is adjacent, but
// when the target lies on a clear MAGIC_BOLT line it zaps instead: the bolt
// deals 12-18 damage and, on a coin flip against the hero, applies Degrade.
// Loot is a potion, with a 1/6 chance (scaling down over 8 drops) of a
// PotionOfHealing instead.
//
// PORTED IN FULL: the instance initializer (:47-60), damageRoll (:62-65),
// attackSkill (:67-70), drRoll (:72-75), canAttack (:77-81), doAttack's branch
// selection (:83-100), zap (:105-130), onZapComplete (:132-135) and createLoot
// (:137-152).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite -- the sprite package is unported. doAttack's
//     `sprite.zap()` branch and zap's miss status line are guarded by a null
//     sprite (the only representable state) and refuse loudly if a sprite
//     ever exists.
//   * AscensionChallenge.statModifier -- exactly 1 without the buff; a hero
//     carrying it refuses (the Shaman/Slime convention).
//   * Badges/Dungeon.fail/GLog -- the hero-killed tail of zap refuses.
//   * Sample/Assets -- the Degrade sound is audio only and is skipped.
//   * DarkBolt is a marker class with no members; -fno-rtti represents it by
//     its JVM binary name in Char::DamageSource, exactly like
//     Shaman$EarthenBolt.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Warlock : public Mob {
public:
	Warlock();

	// Java: @Override public int damageRoll() (:62-65)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:67-70)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:72-75)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:77-81).
	bool canAttack(Char* enemy) override;

	// Java: @Override protected boolean doAttack(Char enemy) (:83-100).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; direct calls on a Warlock (and tests) bind here, exactly
	// like Shaman::doAttack.
	bool doAttack(Char* enemy);

	// Java: public void onZapComplete() (:132-135)
	void onZapComplete();

	// Java: @Override public Item createLoot() (:137-152)
	spd::Ref<items::Item> createLoot() override;

	const char* javaClassName() const override;

protected:
	// Java: protected void zap() (:105-130). Protected and virtual so
	// DwarfKing$DKWarlock can override it (DwarfKing.java:630-636), exactly
	// like Java; the port originally had it private.
	virtual void zap();

private:
	// Java: private static final float TIME_TO_ZAP = 1f; (:45)
	static constexpr float TIME_TO_ZAP = 1.0f;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
