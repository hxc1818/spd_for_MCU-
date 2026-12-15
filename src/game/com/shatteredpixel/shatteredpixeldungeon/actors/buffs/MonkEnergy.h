// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MonkEnergy (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MonkEnergy.java (683 lines): the Monk's energy meter and the five
//   unarmed abilities (Flurry, Focus, Dash, DragonKick, Meditate) with their
//   nested tracker buffs.
//
// PORTED:
//   * MonkEnergy itself: the energy/cooldown fields, icon fade/text/tint,
//     act()'s cooldown tick, desc(), the save pair, gainEnergy() (boss/
//     miniboss/ghoul/ripper/larva/wraith rewards, the Unencumbered Spirit
//     multiplier, the ability-in-progress cap deferral), energyCap(),
//     abilityUsed() (Combined Energy talent bookkeeping), abilitiesEmpowered(),
//     processCombinedEnergy(), actionName()/indicatorColor() and doAction()'s
//     refusal;
//   * the MonkAbility base (name/desc/usable/targetingPrompt) and all five
//     abilities with their real gameplay: Flurry's two strikes, Focus's
//     parry buff, Dash's jump, DragonKick's knockback/paralysis/AOE, Meditate's
//     negative-buff cleanse, wait ticks, empowered heal/resistance and the
//     delayed Recharging/ArtifactRecharge grant;
//   * every nested Buff: UnarmedAbilityTracker, FlurryEmpowerTracker,
//     FlurryCooldownTracker, Focus$FocusBuff, Meditate$MeditateResistance,
//     each registered under its exact JVM name.
//
// REPRESENTATION:
//   * Java's `Integer target` (nullable) is std::optional<int32_t>; Java's
//     `target == null || target == -1` becomes an absent optional or -1.
//   * Java's `MonkAbility[] abilities` is a function returning the five
//     stateless singletons in Java's order (no array-of-objects static init
//     order hazard).
//   * sprite callbacks (attack/jump) run their callback bodies inline: no
//     animation exists headless, the documented reduction Combo.cpp uses.
//   * the anonymous delayed Actor in Meditate is a file-local Actor subclass
//     (DelayedRecharge) holding the hero Ref, since C++ has no anonymous
//     inner classes.
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator (setAction/clearAction/refresh) and BuffIndicator
//     .refreshHero() are unported UI: the action-bar methods keep their pure
//     logic, and every set/clear/refresh call is skipped.
//   * HeroIcon.MONK_ABILITIES and WndMonkAbilities are unported: actionIcon()
//     returns 0 and doAction() refuses loudly.
//   * secondaryVisual() returns a noosa Visual and is omitted with the
//     action bar.
//   * RingOfForce.BrawlersStance is unported: no such buff can exist, so
//     Java's `buff == null || !active` condition is true (the weapon branch
//     is taken), documented at the site.
//   * icon() uses BuffIndicator.MONK_ENERGY, which ui/BuffIndicator.h does
//     not carry yet (READ-ONLY in this wave); the port returns NONE.
//   * GLog, Sample, Speck/Sprite emitters, PixelScene flash and
//     AttackIndicator are unported visual/audio/UI calls and are skipped.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace hero {
class Hero;
namespace talent {
class CombinedEnergyAbilityTracker;
}  // namespace talent
}  // namespace hero

namespace mobs {
class Mob;
}  // namespace mobs

namespace buffs {

class MonkEnergy : public Buff {
public:
	// Java's public save keys (:128-129).
	static constexpr const char* ENERGY = "energy";
	static constexpr const char* COOLDOWN = "cooldown";

	// Java: private static final float MAX_COOLDOWN = 5; (:69).
	static constexpr float MAX_COOLDOWN = 5.0f;

	// Java: public static abstract class MonkAbility (:286-682), declared
	// before the methods that take it.
	class MonkAbility;

	// Java's instance initializer (:62-64): type = POSITIVE.
	MonkEnergy();

	// Java: public float energy = 0; (:66)
	float energy = 0.0f;
	// Java: public int cooldown; (:67) -- currently unused, abilities had
	// cooldowns prior to v2.5.
	int32_t cooldown = 0;

	// Java (:71-74) / (:76-83) / (:85-88) / (:90-97).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;

	// Java (:99-111) / (:113-117) / (:119-126).
	bool act() override;
	void detach() override;
	spd::String desc() override;

	// Java (:131-147).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void gainEnergy(Mob enemy) (:149-209)
	void gainEnergy(mobs::Mob& enemy);
	// Java: public int energyCap() (:211-214)
	int32_t energyCap();
	// Java: public void abilityUsed(MonkAbility abil) (:216-237)
	void abilityUsed(MonkAbility& abil);
	// Java: public boolean abilitiesEmpowered(Hero hero) (:239-242)
	bool abilitiesEmpowered(hero::Hero& hero);
	// Java: public void processCombinedEnergy(
	//     Talent.CombinedEnergyAbilityTracker tracker) (:244-251)
	void processCombinedEnergy(
		hero::talent::CombinedEnergyAbilityTracker& tracker);

	// The ActionIndicator.Action surface (:253-284). ActionIndicator itself is
	// unported; actionName()/indicatorColor() keep their pure logic.
	spd::String actionName();
	int32_t actionIcon();
	int32_t indicatorColor();
	void doAction();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:286-682). The base of the five abilities; nested subclasses are
// defined after it, exactly like ChampionEnemy's champion family.
class MonkEnergy::MonkAbility {
public:
	virtual ~MonkAbility() = default;

	// Java: public static MonkAbility[] abilities (:288-294) -- the five
	// singletons (Flurry, Focus, Dash, DragonKick, Meditate), in Java's order.
	static const spd::ArrayList<MonkAbility*>& abilities();

	// Java's Messages.get(this, ...) class chain (MonkAbility ->
	// java.lang.Object).
	virtual const messages::MessageClass* messageClass() const;

	// Java (:296-298) / (:300-306).
	spd::String name();
	virtual spd::String desc();

	// Java: public abstract int energyCost(); (:308)
	virtual int32_t energyCost() = 0;
	// Java: public boolean usable(MonkEnergy buff) (:310-312)
	virtual bool usable(MonkEnergy& buff);
	// Java: public String targetingPrompt() (:314-316) -- null in Java is
	// the EMPTY String here (the Buff.h convention).
	virtual spd::String targetingPrompt();
	// Java: public abstract void doAbility(Hero hero, Integer target);
	// (:318)
	virtual void doAbility(hero::Hero& hero, std::optional<int32_t> target) = 0;

	// Java (:320-324): the tracker buffs.
	class UnarmedAbilityTracker;
	class FlurryEmpowerTracker;
	class FlurryCooldownTracker;

	// Java (:326-415) / (:417-460) / (:462-526) / (:528-619) / (:621-680).
	class Flurry;
	class Focus;
	class Dash;
	class DragonKick;
	class Meditate;
};

// Java (:320): public static class UnarmedAbilityTracker extends FlavourBuff.
class MonkEnergy::MonkAbility::UnarmedAbilityTracker : public FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:322).
class MonkEnergy::MonkAbility::FlurryEmpowerTracker : public FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:324).
class MonkEnergy::MonkAbility::FlurryCooldownTracker : public FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:326-415).
class MonkEnergy::MonkAbility::Flurry : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	bool usable(MonkEnergy& buff) override;
	spd::String desc() override;
	spd::String targetingPrompt() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:417-460).
class MonkEnergy::MonkAbility::Focus : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	bool usable(MonkEnergy& buff) override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
	const messages::MessageClass* messageClass() const override;

	// Java (:441-458).
	class FocusBuff;
};

// Java (:441-458): public static class FocusBuff extends Buff.
class MonkEnergy::MonkAbility::Focus::FocusBuff : public Buff {
public:
	FocusBuff();
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:462-526).
class MonkEnergy::MonkAbility::Dash : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	spd::String targetingPrompt() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:528-619).
class MonkEnergy::MonkAbility::DragonKick : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	spd::String desc() override;
	spd::String targetingPrompt() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:621-680).
class MonkEnergy::MonkAbility::Meditate : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
	const messages::MessageClass* messageClass() const override;

	// Java (:675-679): public static class MeditateResistance extends
	// FlavourBuff, acting just before the hero.
	class MeditateResistance;
};

// Java (:675-679).
class MonkEnergy::MonkAbility::Meditate::MeditateResistance
	: public FlavourBuff {
public:
	MeditateResistance();
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
