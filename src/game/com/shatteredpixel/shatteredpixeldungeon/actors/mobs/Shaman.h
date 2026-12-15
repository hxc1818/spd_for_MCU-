// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Shaman.java (194 lines, including RedShaman, BlueShaman and PurpleShaman)
//
// A ranged caster mob. It attacks in melee when the target is adjacent, but
// when the target lies on a clear MAGIC_BOLT line it zaps instead: a coin flip
// applies a subclass-specific debuff, then 6-15 bolt damage lands. Loot is a
// wand from the SHAMAN_WAND limited drop (chance shrinks by 1/3 per drop).
//
// PORTED IN FULL: the instance initializer (:46-55), damageRoll (:57-60),
// attackSkill (:62-65), drRoll (:67-70), canAttack (:72-76), lootChance
// (:78-83), createLoot (:85-89), doAttack's branch selection (:91-108),
// zap (:113-137), onZapComplete (:141-144), random() (:184-193) and the three
// subclasses' constructors + debuff overrides (:151-182).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite -- the sprite package is unported. doAttack's
//     `sprite.zap()` branch and zap's miss status line are guarded by a null
//     sprite (the only representable state) and refuse loudly if a sprite
//     ever exists.
//   * AscensionChallenge.statModifier -- exactly 1 without the buff; a hero
//     carrying it refuses (the Slime/Skeleton convention).
//   * Badges/Dungeon.fail/GLog -- the hero-killed tail of zap refuses.
//   * Sample/Assets -- the debuff sound is audio only and is skipped.
//   * EarthenBolt is a marker class with no members; -fno-rtti represents it
//     by its JVM binary name in Char::DamageSource, exactly like
//     DM100$LightningBolt (no C++ class hierarchy).
//   * description() delegates to Mob's documented Messages refusal: the
//     port has no mob message-class chain yet, so Java's spell_desc append
//     cannot be reached.
//
// NESTED CLASSES: RedShaman, BlueShaman and PurpleShaman are concrete
// Bundlables and are registered under their JVM binary names (with '$'); the
// abstract base is not restorable and is not registered.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Shaman : public Mob {
public:
	Shaman();

	// Java: @Override public int damageRoll() (:57-60)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:62-65)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:67-70)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:72-76).
	// The bolt-reach disjunct is now real: Ballistica is ported.
	bool canAttack(Char* enemy) override;

	// Java: @Override public float lootChance() (:78-83)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:85-89)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override protected boolean doAttack(Char enemy) (:91-108).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; direct calls on a Shaman (and tests) bind here, exactly
	// like DM100::doAttack and Mob::fixTime's documented shadows.
	bool doAttack(Char* enemy);

	// Java: public void onZapComplete() (:141-144)
	void onZapComplete();

	// Java: @Override public String description() (:146-149). Mob's body is
	// already a documented refusal (the mob Messages chain is unported); see
	// the .cpp for the unreachable spell_desc append.
	spd::String description() override;

	// Java: public static Class<? extends Shaman> random() (:184-193).
	// Java's Class object is the Bundlable registry entry (-fno-rtti).
	static const spd::Class* random();

	// Java: public static class RedShaman extends Shaman (:151-160),
	// BlueShaman (:162-171), PurpleShaman (:173-182).
	//
	// Declared here and DEFINED after Shaman's closing brace: C++ regards the
	// enclosing class as incomplete inside its own member-specification, so a
	// nested class cannot name it as a base there. Out-of-line nested
	// definitions keep Java's type nesting (and the '$' registry names) with
	// a complete base.
	class RedShaman;
	class BlueShaman;
	class PurpleShaman;

protected:
	// Java: protected abstract void debuff(Char enemy); (:139)
	virtual void debuff(Char* enemy) = 0;

private:
	// Java: private void zap() (:113-137)
	void zap();
};

// Java: public static class RedShaman extends Shaman (:151-160)
class Shaman::RedShaman : public Shaman {
public:
	RedShaman();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void debuff(Char enemy) (:156-159)
	void debuff(Char* enemy) override;
};

// Java: public static class BlueShaman extends Shaman (:162-171)
class Shaman::BlueShaman : public Shaman {
public:
	BlueShaman();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void debuff(Char enemy) (:167-170)
	void debuff(Char* enemy) override;
};

// Java: public static class PurpleShaman extends Shaman (:173-182)
class Shaman::PurpleShaman : public Shaman {
public:
	PurpleShaman();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void debuff(Char enemy) (:178-181)
	void debuff(Char* enemy) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
