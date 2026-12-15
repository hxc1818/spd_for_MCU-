// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.Challenge (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/duelist/Challenge.java (350 lines).
//
// WHAT THIS IS: the Duelist armor ability that picks a nearby enemy and
// freezes every other hostile participant in a 1v1 duel:
//   * Challenge: baseChargeUse 50, the prompt/targetedPos overrides, the
//     Elimination Match charge discount (:76-84), the target validation and
//     the blink-to-target scan of activate (:86-193), and talents();
//   * the three nested helpers, each a TOP-LEVEL C++ class in this namespace
//     named by its Java simple name (the Talent.h precedent for Java
//     Outer$Inner): EliminationMatchTracker, DuelParticipant and
//     SpectatorFreeze. Every javaClassName()/messageClass() string keeps the
//     exact '$' JVM binary name.
//
// PORTED IN FULL (headless):
//   * Challenge: baseChargeUse, targetingPrompt(), targetedPos(), chargeUse()
//     (the elimination-match discount is real), the target/duel/alignment
//     gates, the passable-array build, the PathFinder distance maps, the
//     Close the Gap blink scan, the freeze loop, the two DuelParticipant
//     affects and the Mob aggro, exactly in Java's order;
//   * DuelParticipant: DURATION, left/takenDmg, addDamage(), act(), the
//     entire detach() (invigorating-victory healing math, elimination
//     tracker, the spectator/duel cleanup loop), desc(), icon helpers and
//     both save keys ("left", "taken_dmg");
//   * SpectatorFreeze: the BlobImmunity immunity set and detach()'s
//     Actor.delayChar refund;
//   * EliminationMatchTracker: Java's empty FlavourBuff.
//
// LOUD, DOCUMENTED STUBS:
//   * Challenge::icon() is NOT declared: Java returns the unported
//     HeroIcon.CHALLENGE, so the inherited ArmorAbility::icon() loud stub is
//     the port's answer (ArmorAbility.h's own policy).
//   * DuelParticipant::icon() -- BuffIndicator.CHALLENGE has no ported
//     constant (BuffIndicator.h is outside this batch's files).
//   * SpectatorFreeze::fx(boolean) -- CharSprite.State add/remove; a null
//     sprite is a no-op, a real one refuses (the Doom.cpp precedent).
//   * Challenge::activate stops at `armor.charge -= chargeUse(hero)`:
//     ClassArmor is unported and never dereferenced. Invisibility.dispel(),
//     the hero sprite zap, hero.next() and the EliminationMatchTracker detach
//     that Java runs afterwards are therefore unreachable here (documented in
//     the .cpp).
//   * GLog.w() validation messages are skipped (GLog is unported, the
//     Mageroyal precedent); the branches keep Java's control flow.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace duelist {

// Java: public class Challenge extends ArmorAbility (Challenge.java:55).
class Challenge : public ArmorAbility {
public:
	// Java's instance initializer (:57-59): baseChargeUse = 50f.
	Challenge();

	// Java (:71-74): return dst unchanged. C++ SHADOW of the non-virtual
	// ArmorAbility::targetedPos (the frozen base header; SpiritHawk.h documents
	// the same divergence for useTargeting): calls through ArmorAbility* bind
	// the base stub, direct calls bind this.
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:66-69): Messages.get(this, "prompt").
	spd::String targetingPrompt() override;

	// Java (:76-84): the ArmorAbility charge, discounted by Elimination Match.
	float chargeUse(Hero& hero) override;

	// Java (:86-193). PARTIAL, see the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;

	// Java (:195-198), declaration order.
	std::vector<Talent> talents() override;

	const messages::MessageClass* messageClass() const override;

	// Java's getClass().getName() for a concrete ability. ArmorAbility's body
	// returns the ABSTRACT base's name, so a concrete port must override it or
	// its saves would carry "...ArmorAbility" and not restore.
	const char* javaClassName() const override;
};

// Java: public static class EliminationMatchTracker extends FlavourBuff{}
// (Challenge.java:200).
class EliminationMatchTracker : public buffs::FlavourBuff {
public:
	EliminationMatchTracker() = default;
	~EliminationMatchTracker() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class DuelParticipant extends Buff
// (Challenge.java:202-321).
class DuelParticipant : public buffs::Buff {
public:
	// Java: public static float DURATION = 10f; (:204). Mutable in Java, so a
	// real (non-constexpr) static here; defined in the .cpp.
	static float DURATION;

	// Java's field initializers (:206-207): left = (int)DURATION, takenDmg = 0.
	DuelParticipant();

	// Java (:209-212) -- LOUD STUB, see the header note.
	int32_t icon() override;

	// Java (:214-217).
	float iconFadePercent() override;

	// Java (:219-222): Integer.toString(left).
	spd::String iconTextDisplay() override;

	// Java (:224-226).
	void addDamage(int32_t dmg);

	// Java (:228-251).
	bool act() override;

	// Java (:253-298).
	void detach() override;

	// Java (:300-303).
	spd::String desc() override;

	// Java (:305-320). Java's keys verbatim.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int left = (int)DURATION; (:206)
	int32_t left = 0;
	// Java: private int takenDmg = 0; (:207)
	int32_t takenDmg = 0;
};

// Java: public static class SpectatorFreeze extends FlavourBuff
// (Challenge.java:323-349).
class SpectatorFreeze : public buffs::FlavourBuff {
public:
	// Java's initializers (:345-347): the BlobImmunity immunity set.
	SpectatorFreeze();

	// Java (:325-335) -- LOUD STUB when a sprite exists, see the header note.
	void fx(bool on) override;

	// Java (:337-343): give the frozen time back when the freeze ends.
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
