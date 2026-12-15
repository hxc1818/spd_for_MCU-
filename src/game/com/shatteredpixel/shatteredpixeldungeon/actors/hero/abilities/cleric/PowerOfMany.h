// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.PowerOfMany (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/PowerOfMany.java (415 lines).
//
// WHAT THIS IS: the Cleric armor ability that empowers an existing ally (or
// creates a LightAlly from thin air), plus its two nested helpers:
// PowerOfMany$PowerBuff (the empowerment buff) and PowerOfMany$LightAlly (the
// summoned companion).
//
// STRUCTURE: the Java nested helpers are TOP-LEVEL C++ classes in this
// namespace, named by their Java simple names -- the Talent.h precedent for
// Java Outer$Inner helpers. Every javaClassName()/messageClass() string keeps
// the exact '$' JVM binary name.
//
// LIGHTALLY -- DirectableAlly IS UNPORTED. Java's LightAlly extends
// DirectableAlly (which extends NPC extends Mob), but DirectableAlly.java has
// no C++ port, so LightAlly derives from Mob and carries exactly the
// DirectableAlly subset this helper uses, with DirectableAlly.java as the
// source of each carried member:
//   * the instance initializer (:32-42): alignment = ALLY, intelligentAlly =
//     true, WANDERING/HUNTING state objects, state = WANDERING,
//     actPriority = MOB_PRIO + 1;
//   * attacksAutomatically/defendingPos/movingToDefendPos (:44-47);
//   * defendPos/clearDefensingPos/followHero/targetChar/aggro/directTocell
//     (:49-98) -- clearDefensingPos is carried too because directTocell's
//     callers use it;
//   * the private Wandering/Hunting inner states (:117-171) and the
//     "defend_pos"/"moving_to_defend" bundle keys (:100-115).
// NPC.java's own initializer and act() are reproduced/documented in the .cpp
// (EXP = 0; the Bestiary bookkeeping has no headless effect without a hero).
// LightAllySprite is a sprite class: unported, documented, not ported.
//
// PORTED IN FULL (headless):
//   * PowerBuff: DURATION, the initializer (POSITIVE + announced), the act()
//     gate on the unported BeamingRay/LifeLink buffs (queried by name),
//     iconFadePercent() and the base save format;
//   * LightAlly: the fields above, HP/HT = 80, the INORGANIC property, the
//     AllyBuff immunity, both constructors (cls = HeroClass.values()[Random
//     .Int(5)] -- Java never picks the sixth class), attackSkill/damageRoll/
//     drRoll/speed, the carried state classes, the save keys;
//   * PowerOfMany: chargeUse() (0 while a LightAlly is empowered),
//     getPoweredAlly(), talents() and messageClass().
//
// LOUD, DOCUMENTED STUBS:
//   * PowerOfMany::targetingPrompt() -- with no PrismaticGuard/RockArmor
//     buff and no Stasis ally (all unported, the only representable state)
//     the Java result is exact: prompt_ally for a LightAlly, prompt_default
//     for no ally, null (the empty String) otherwise. An attached
//     PrismaticGuard or RockArmor test double refuses, because isEmpowered()
//     has no port.
//   * PowerOfMany::useTargeting() is a C++ SHADOW of the non-virtual
//     ArmorAbility::useTargeting (frozen base): a PowerOfMany-typed call
//     returns false like Java, an ArmorAbility-typed call binds the base.
//   * PowerOfMany::activate() -- the ally selection/direction, the LightAlly
//     creation (GameScene.add reduced to level.mobs.add in a headless world,
//     the CavesBossLevel::seal precedent), the PowerBuff and Barrier
//     applications are real; GLog messages are skipped (GLog unported,
//     Mageroyal precedent); armor.charge/updateQuickslot refuse because
//     ClassArmor is unported, so the sprite/Sample/Invisibility/spendAndNext
//     tail is unreachable.
//   * PowerBuff::icon() and LightAlly's state visuals -- BuffIndicator.
//     MANY_POWER has no ported constant (BuffIndicator.h is outside this
//     batch), CharSprite/LightAllySprite are unported.
//   * PowerBuff::detach()'s Dungeon.observe/GameScene.updateFog fog refresh
//     refuses as one unit (Dungeon::observe is a loud stub, updateFog is
//     unported).
//   * PowerOfMany::icon() is NOT declared: Java returns the unported
//     HeroIcon.POWER_OF_MANY constant, so the inherited ArmorAbility::icon()
//     loud stub is the port's answer (ArmorAbility.h's own policy).
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

// Java: public class PowerOfMany extends ArmorAbility
// (PowerOfMany.java:62).
class PowerOfMany : public ArmorAbility {
public:
	// Java (:64-70): 0 while the empowered ally is a LightAlly, else the
	// base cost.
	float chargeUse(Hero& hero) override;

	// Java (:72-99). PARTIAL, see the header note.
	spd::String targetingPrompt() override;

	// Java (:101-103): always false. C++ SHADOW of the non-virtual
	// ArmorAbility::useTargeting -- see the header note.
	bool useTargeting();

	// Java (:105-180). PARTIAL, see the header note. `target` is Java's
	// Integer target; -1 is the port's sentinel for Java's null.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:187-190), declaration order.
	std::vector<Talent> talents() override;

	// Java: public static Char getPoweredAlly() (:192-199) -- the first char
	// carrying a PowerBuff, or null.
	static Char* getPoweredAlly();

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class PowerBuff extends FlavourBuff
// (PowerOfMany.java:201-242).
class PowerBuff : public buffs::FlavourBuff {
public:
	// Java: public static float DURATION = 100f; (:203) -- NOT final.
	static float DURATION;

	// Java's instance initializer (:205-208): POSITIVE + announced.
	PowerBuff();

	// Java: @Override public int icon() (:210-213) -- LOUD STUB, see the
	// header.
	int32_t icon() override;

	// Java: @Override public float iconFadePercent() (:215-218).
	float iconFadePercent() override;

	// Java: @Override public void fx(boolean on) (:220-224) -- CharSprite.
	void fx(bool on) override;

	// Java: @Override public boolean act() (:226-234).
	bool act() override;

	// Java: @Override public void detach() (:236-241).
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class LightAlly extends DirectableAlly
// (PowerOfMany.java:244-353). DirectableAlly is unported: see the header note
// for the carried subset and its Java source lines.
class LightAlly : public mobs::Mob {
public:
	// Java's instance initializer (:246-254) and field default, then the
	// no-arg constructor (:258-261).
	LightAlly();

	// Java: public LightAlly(int heroLevel) (:263-266).
	explicit LightAlly(int32_t heroLevel);

	// Java: @Override protected boolean act() (:268-281).
	bool act() override;

	// Java: @Override public void defendPos(int cell) (:283-287).
	void defendPos(int cell);

	// Java: public void clearDefensingPos() (DirectableAlly.java:56-59).
	void clearDefensingPos();

	// Java: @Override public void followHero() (:289-293).
	void followHero();

	// Java: @Override public void targetChar(Char ch) (:295-299).
	void targetChar(Char* ch);

	// Java: @Override public void aggro(Char ch) (DirectableAlly.java:75-81).
	// C++ SHADOW of the non-virtual Mob::aggro.
	void aggro(Char* ch);

	// Java: public void directTocell( int cell ) (DirectableAlly.java:83-98).
	void directTocell(int cell);

	// Java: @Override public int attackSkill(Char target) (:301-304).
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int damageRoll() (:306-309).
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:311-314).
	int32_t drRoll() override;

	// Java: @Override public float speed() (:316-328).
	float speed() override;

	// Java: Mob.description() -> Messages.get(this, "desc").
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:340-345),
	// after DirectableAlly's (:103-108).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// Java: private class Wandering extends Mob.Wandering
	// (DirectableAlly.java:117-157).
	class Wandering : public mobs::Mob::Wandering {
	public:
		explicit Wandering(LightAlly& ally);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		// mob_ is already the Mob& base; LightAlly& is kept to reach the
		// carried DirectAlly fields without a cast.
		LightAlly& ally_;
	};

	// Java: private class Hunting extends Mob.Hunting
	// (DirectableAlly.java:159-171).
	class Hunting : public mobs::Mob::Hunting {
	public:
		explicit Hunting(LightAlly& ally);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		LightAlly& ally_;
	};

	// Java: HeroClass cls; (PowerOfMany.java:256), package-private. C++ has
	// no null enum: WARRIOR is the placeholder until the constructor or a
	// restored bundle assigns the real class (Java's null would crash the
	// sprite, which is unported anyway).
	HeroClass cls = HeroClass::WARRIOR;

protected:
	// Java fields carried from DirectableAlly (:44-47), protected there.
	bool attacksAutomatically = true;
	int32_t defendingPos = -1;
	bool movingToDefendPos = false;
};

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
