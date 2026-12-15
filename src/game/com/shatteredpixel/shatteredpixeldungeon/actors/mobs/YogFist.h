// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   YogFist.java (645 lines, including the six concrete fists)
//
// WHAT THIS IS: one of the six fists that orbit Yog-Dzewa in the final boss
// fight. The base class is a 300 HP demonic boss whose ranged attack uses a
// MAGIC_BOLT line whenever rangedCooldown has expired; each concrete fist
// overrides zap() (and often act()/damage()) with its own element. Every fist
// is invulnerable while it stands within 4 cells of the exit-anchored Yog
// position (exit + 3*width), and damage feeds the hero's LockedFloor timer.
//
// PORTED IN FULL (logic identical):
//   * the base initializer (:67-81): HP/HT 300, defenseSkill 20,
//     viewDistance Light.DISTANCE, EXP 25, maxLvl -2, HUNTING, BOSS+DEMONIC,
//     and Sleep immunity (:193-195);
//   * rangedCooldown/incrementRangedCooldown (:83-88), act (:90-101),
//     canAttack (:103-110), isNearYog/isInvulnerable (:112-126), doAttack
//     (:128-146), damage (:148-159), die (:161-169), zap/onZapComplete
//     (:171-176), attackSkill/damageRoll/drRoll (:178-191),
//     description (:197-200) and the ranged_cooldown save keys (:202-214).
//   * BurningFist (:216-287): water evaporation, Fire seeding and the
//     burning zap; Frost immunity, StormCloud/GeyserTrap resistance.
//   * SoiledFist (:289-397): grass furrowing/spreading, the grass-count
//     damage reduction, the Burning exact-class exception, incomingDOT's
//     Burning subtraction, and the Roots zap.
//   * RottingFist (:399-464): ToxicGas seeding, water healing, the Bleeding
//     conversion (bypassing direct damage), Ooze on melee, ToxicGas immunity.
//   * RustedFist (:466-499): 22-44 damage, the Viscosity deferred-damage
//     branch, the Cripple zap, LARGE/INORGANIC.
//   * BrightFist (:501-567): no ranged cooldown, the LightBeam damage source,
//     the blinding zap, and the half-HP teleport/Blindness reaction.
//   * DarkFist (:569-643): no ranged cooldown, the DarkBolt damage source,
//     the Light-weakening zap, and the half-HP teleport/Light-detach
//     reaction.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite/FistSprite -- the sprite package is unported. Every visual
//     branch is guarded by a null sprite (the only representable state) and
//     refuses loudly if a sprite ever exists.
//   * FistSprite, CellEmitter, Speck, LeafParticle, FloatingText, GLog and
//     Badges -- unported VFX/UI; the gameplay half of each statement is kept.
//   * Viscosity (items.armor.glyphs) -- unported. RustedFist's deferred-damage
//     branch refuses loudly; a source already named Viscosity$DeferedDamage
//     still takes Java's else branch (super.damage) by dotted name.
//   * Sickle -- unported. Its HarvestBleedTracker query is written as the
//     exact dotted class name, so it is null (Java's no-tracker state) until
//     the class lands.
//   * YogDzewa -- unported in this worktree. die()'s processFistDeath loop is
//     omitted with a comment: no char can be a YogDzewa until that class is
//     ported, and the sibling sw-w26-yog-dzewa branch wires it at
//     integration.
//   GeyserTrap IS ported, but it is only a resistance-table name here, so it
//   is spelled as a literal instead of included.
//
// NESTED CLASSES: the six fists are registered under their JVM binary names
// (with '$'). They are defined after YogFist's closing brace because C++
// regards the enclosing class as incomplete inside its own
// member-specification (the Elemental/Shaman convention).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class YogFist : public Mob {
public:
	YogFist();

	// Java: public static final String RANGED_COOLDOWN = "ranged_cooldown";
	// (:202)
	static constexpr const char* RANGED_COOLDOWN = "ranged_cooldown";

	// Java: @Override protected boolean act() (:90-101). Public because
	// Mob::act() is public (C++ cannot narrow access).
	bool act() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:103-110)
	bool canAttack(Char* enemy) override;

	// Java: @Override public boolean isInvulnerable(Class effect)
	// (:119-126). The parameter is the dotted class name (-fno-rtti).
	bool isInvulnerable(const char* effect) override;

	// Java: @Override protected boolean doAttack( Char enemy ) (:128-146).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; direct calls on a YogFist (and tests) bind here, exactly
	// like Elemental::doAttack and Goo::doAttack.
	bool doAttack(Char* enemy);

	// Java: @Override public void damage(int dmg, Object src) (:148-159)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:161-169). The cause
	// parameter is gone with Char's signature (Char.h documents the same
	// drop); see the .cpp for the omitted YogDzewa callback.
	void die() override;

	// Java: @Override public int attackSkill( Char target ) (:178-181)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int damageRoll() (:183-186)
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:188-191)
	int32_t drRoll() override;

	// Java: @Override public String description() (:197-200)
	spd::String description() override;

	// Java: @Override public void storeInBundle( Bundle bundle )
	// (:204-208) / restoreFromBundle( Bundle bundle ) (:210-214)
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void onZapComplete() (:173-176)
	void onZapComplete();

	// Java's concrete nested subclasses (:216-643), declared here and
	// defined after YogFist's closing brace (see the header note).
	class BurningFist;
	class SoiledFist;
	class RottingFist;
	class RustedFist;
	class BrightFist;
	class DarkFist;

protected:
	// Java: protected void incrementRangedCooldown() (:86-88) -- virtual in
	// Java; BrightFist/DarkFist override it as a no-op.
	virtual void incrementRangedCooldown();

	// Java: protected boolean isNearYog() (:114-117)
	bool isNearYog();

	// Java: protected abstract void zap() (:171)
	virtual void zap() = 0;

	// Java: private float rangedCooldown; (:83). Private in Java; protected
	// here so the unit-test probe can drive it (the Elemental::rangedCooldown
	// convention -- Java's own tests subclass the same way).
	float rangedCooldown = 0.0f;

	// Java: protected boolean canRangedInMelee = true; (:84)
	bool canRangedInMelee = true;

private:
	// Java: private boolean invulnWarned = false; (:112). Its only effect was
	// the GLog warning, which is unported (see the .cpp).
	bool invulnWarned = false;
};

// ---------------------------------------------------------------------------
// Java's static nested classes, in declaration order.
// ---------------------------------------------------------------------------

// Java: public static class BurningFist extends YogFist (:216-287)
class YogFist::BurningFist : public YogFist {
public:
	BurningFist();

	const char* javaClassName() const override;

	// Java: @Override public boolean act() (:224-255)
	bool act() override;

protected:
	// Java: @Override protected void zap() (:257-278)
	void zap() override;
};

// Java: public static class SoiledFist extends YogFist (:289-397)
class YogFist::SoiledFist : public YogFist {
public:
	SoiledFist();

	const char* javaClassName() const override;

	// Java: @Override public boolean act() (:295-323)
	bool act() override;

	// Java: @Override public void damage(int dmg, Object src) (:325-342)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int incomingDOT() (:344-357).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Char::incomingDOT() is non-virtual in the
	// frozen base (Char.h). Direct calls on a SoiledFist bind here; a
	// Char-typed call binds the base, the same documented divergence as
	// YogFist::doAttack.
	int32_t incomingDOT();

protected:
	// Java: @Override protected void zap() (:359-389)
	void zap() override;

private:
	// Java: private boolean canSpreadGrass(int cell) (:391-395)
	bool canSpreadGrass(int32_t cell);
};

// Java: public static class RottingFist extends YogFist (:399-464)
class YogFist::RottingFist : public YogFist {
public:
	RottingFist();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:407-418)
	bool act() override;

	// Java: @Override public void damage(int dmg, Object src) (:420-440)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:448-458)
	int32_t attackProc(Char* enemy, int32_t damage) override;

protected:
	// Java: @Override protected void zap() (:442-446)
	void zap() override;
};

// Java: public static class RustedFist extends YogFist (:466-499)
class YogFist::RustedFist : public YogFist {
public:
	RustedFist();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:475-478)
	int32_t damageRoll() override;

	// Java: @Override public void damage(int dmg, Object src) (:480-491)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

protected:
	// Java: @Override protected void zap() (:493-497)
	void zap() override;
};

// Java: public static class BrightFist extends YogFist (:501-567)
class YogFist::BrightFist : public YogFist {
public:
	// Java: public static class LightBeam{} (:517) -- the damage-source marker
	// that lets resistances tell a melee hit from the magical beam.
	class LightBeam {};

	BrightFist();

	const char* javaClassName() const override;

	// Java: @Override public void damage(int dmg, Object src) (:543-565)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

protected:
	// Java: @Override protected void incrementRangedCooldown() (:511-514)
	void incrementRangedCooldown() override;

	// Java: @Override protected void zap() (:519-541)
	void zap() override;
};

// Java: public static class DarkFist extends YogFist (:569-643)
class YogFist::DarkFist : public YogFist {
public:
	// Java: public static class DarkBolt{} (:583)
	class DarkBolt {};

	DarkFist();

	const char* javaClassName() const override;

	// Java: @Override public void damage(int dmg, Object src) (:613-641)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

protected:
	// Java: @Override protected void incrementRangedCooldown() (:577-580)
	void incrementRangedCooldown() override;

	// Java: @Override protected void zap() (:585-611)
	void zap() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
