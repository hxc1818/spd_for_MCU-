// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.SpiritHawk (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/huntress/SpiritHawk.java (280 lines).
//
// WHAT THIS IS: the Huntress armor ability that summons the SpiritHawk
// familiar (100 turns) and, while it exists, re-directs it for free.
//
// STRUCTURE: the Java nested helper SpiritHawk$HawkAlly is a TOP-LEVEL C++
// class in this namespace, named by its Java simple name (the Talent.h
// precedent). javaClassName()/messageClass() keep the exact '$' JVM name.
//
// PORTED IN FULL (headless):
//   * targetingPrompt()/chargeUse()'s getHawk() branch: with a live hawk the
//     charge is 0 and the prompt is Messages.get(this, "prompt"); with none
//     the ArmorAbility base answers (empty prompt -> no targeting, 35 charge);
//   * the spawn-point scan of activate() (PathFinder::NEIGHBOURS8,
//     Actor::findChar, Level::passable/avoid);
//   * HawkAlly: HP/HT 10, defenseSkill 60, flying, viewDistance/baseSpeed
//     talent math, the dodge counter (INFINITE_EVASION), damageRoll,
//     attackProc's Blindness/Cripple durations, the 100-turn clock, the
//     save keys ("dodges_used", "time_remaining") and its Messages text.
//
// PORT NOTES / LOUD STUBS:
//   * DirectableAlly (and HawkSprite) are NOT ported. HawkAlly derives from
//     Mob and carries the DirectableAlly subset it uses (alignment ALLY,
//     intelligentAlly, actPriority, attacksAutomatically, defendingPos,
//     movingToDefendPos, defendPos/followHero/targetChar/aggro/directTocell
//     and the "defend_pos"/"moving_to_defend" save keys), copied from
//     DirectableAlly.java:33-115. DirectableAlly's own AI states are not
//     reproduced: the Mob states stay in place (documented in the .cpp).
//   * activate()'s armor.charge/updateQuickslot, GameScene.add and the
//     ScrollOfTeleportation appear refuse (ClassArmor, GameScene and the
//     scroll are unported). GLog's "no_space" is skipped.
//   * spriteClass/HawkSprite are not ported; sprite() stays Mob's refusal.
//   * Math.ceil(speed()) fog update in act() is rendering only, skipped.
//   * icon() is NOT declared: Java returns HeroIcon.SPIRIT_HAWK (unported),
//     so the inherited ArmorAbility::icon() loud stub answers.
//   * useTargeting() is a C++ SHADOW, not an override: the frozen
//     ArmorAbility.h declares it non-virtual.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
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
namespace huntress {

class HawkAlly;

// Java: public class SpiritHawk extends ArmorAbility (SpiritHawk.java:55).
class SpiritHawk : public ArmorAbility {
public:
	// Java's instance initializer (:71-73): baseChargeUse = 35f.
	SpiritHawk();

	// Java (:57-64).
	spd::String targetingPrompt() override;

	// Java (:66-69) -- C++ SHADOW of the non-virtual ArmorAbility method,
	// see the header note.
	bool useTargeting();

	// Java (:75-82).
	float chargeUse(Hero& hero) override;

	// Java (:84-122). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:129-132).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:134-141): the live hawk, or null.
	static HawkAlly* getHawk();
};

// Java: public static class HawkAlly extends DirectableAlly
// (SpiritHawk.java:143-293). DirectableAlly is unported; see the header note.
class HawkAlly : public mobs::Mob {
public:
	// Java's initializer (:145-163) plus the DirectableAlly one
	// (DirectableAlly.java:32-42).
	HawkAlly();

	// Java (:165-168): always 60.
	int32_t attackSkill(Char* target) override;

	// Java (:173-181): a guaranteed dodge while Swift Spirit dodges remain.
	int32_t defenseSkill(Char* enemy) override;

	// Java (:183-186): Random.NormalIntRange(5, 10).
	int32_t damageRoll() override;

	// Java (:188-211): Blindness/Cripple by Go for the Eyes points.
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java (:213-226).
	bool act() override;

	// Java (:228-232): stops flying, then Mob's death.
	void die() override;

	// Java (:240-245).
	void destroy() override;

	// Java's save keys, DirectableAlly's included (:277-292).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// The DirectableAlly surface HawkAlly uses (DirectableAlly.java:44-115).
	void defendPos(int32_t cell);
	void followHero();
	void targetChar(Char* ch);
	void directTocell(int32_t cell);
	// C++ SHADOW of the non-virtual Mob::aggro (DirectableAlly overrides it
	// in Java).
	void aggro(Char* ch);

	// Java: description() (:265-275) -- Messages text plus the remaining
	// turns and guaranteed dodges.
	spd::String description() override;

	// Port seam (not a Java declaration): the Messages class chain.
	const messages::MessageClass* messageClass() const;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void spend(float time) (:234-238). C++
	// SHADOW: Char::spend is non-virtual in the frozen Actor.h/Char.h, so
	// scheduler-driven spending binds the base and does not tick the hawk's
	// clock; direct calls do (documented, the Char.h divergence).
	void spend(float time);

private:
	// Java: private int dodgesUsed = 0; (:170)
	int32_t dodgesUsed = 0;
	// Java: private float timeRemaining = 100f; (:171)
	float timeRemaining = 100.0f;

	// Java: DirectableAlly's fields (unported base, copied here).
	bool attacksAutomatically = true;
	int32_t defendingPos = -1;
	bool movingToDefendPos = false;
};

}  // namespace huntress
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
