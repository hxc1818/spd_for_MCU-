// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MonkEnergy (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MonkEnergy.java (683 lines): the Monk's energy meter. A POSITIVE Buff
//   on the Hero that builds energy from kills, caps it by hero level, and
//   feeds the unarmed abilities. Its nested MonkAbility family carries the
//   per-ability cost/eligibility logic and the tracker buffs the abilities
//   attach.
//
// PORTED:
//   * the energy/cooldown meter, act()/detach()/desc()/save pair;
//   * gainEnergy()'s boss/miniboss/half-energy table, the Unencumbered Spirit
//     talent multipliers and the cap rules;
//   * energyCap(), abilitiesEmpowered(), abilityUsed() (with the Combined
//     Energy talent bookkeeping) and processCombinedEnergy();
//   * MonkAbility's base contract (energyCost/usable/doAbility) and the five
//     concrete abilities' cost/eligibility overrides;
//   * the registered nested buffs: UnarmedAbilityTracker, FlurryEmpowerTracker,
//     FlurryCooldownTracker, Focus$FocusBuff, Meditate$MeditateResistance;
//   * Focus's and Meditate's doAbility(), which are fully expressible.
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator / BuffIndicator.refreshHero / WndMonkAbilities are
//     unported UI.
//   * Flurry/Dash/DragonKick doAbility bodies are sprite-animation and
//     cell-selector driven (AttackIndicator, sprite callbacks, GLog); they
//     refuse loudly. Nothing in this build can invoke them (the window is
//     unported).
//   * icon() uses BuffIndicator.MONK_ENERGY (68), which ui/BuffIndicator.h
//     does not carry yet (READ-ONLY in this wave); the port returns NONE.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace mobs {
class Mob;
}  // namespace mobs

namespace hero {
namespace talent {
class CombinedEnergyAbilityTracker;
}  // namespace talent
}  // namespace hero

namespace buffs {

class MonkEnergy : public Buff {
public:
	// Java: private static final float MAX_COOLDOWN = 5; (:70). Public here
	// like Level's private constants: a compile-time value tests pin.
	static constexpr float MAX_COOLDOWN = 5.0f;

	// Java: public static String ENERGY = "energy"; (:144) /
	// public static String COOLDOWN = "cooldown"; (:145).
	static constexpr const char* ENERGY = "energy";
	static constexpr const char* COOLDOWN = "cooldown";

	// -----------------------------------------------------------------
	// Java: public static abstract class MonkAbility (:174-683).
	// -----------------------------------------------------------------
	class MonkAbility {
	public:
		virtual ~MonkAbility() = default;

		// Java: public abstract int energyCost(); (:194)
		virtual int32_t energyCost() = 0;

		// Java: public boolean usable(MonkEnergy buff) (:196-198)
		virtual bool usable(MonkEnergy& buff);

		// Java: public abstract void doAbility(Hero hero, Integer target);
		// (:208). Java's nullable Integer is std::optional.
		virtual void doAbility(hero::Hero& hero, std::optional<int32_t> target) = 0;

		// Java (:210-320): the tracker buffs. The three simple ones are
		// defined inline; Focus and Meditate are forward-declared (they hold
		// nested buffs of their own) and defined after MonkEnergy.
		class UnarmedAbilityTracker : public FlavourBuff {
		public:
			const char* javaClassName() const override;
			bool isInstanceOf(const char* javaClassName) const override;
			const messages::MessageClass* messageClass() const override;
		};
		class FlurryEmpowerTracker : public FlavourBuff {
		public:
			const char* javaClassName() const override;
			bool isInstanceOf(const char* javaClassName) const override;
			const messages::MessageClass* messageClass() const override;
		};
		class FlurryCooldownTracker : public FlavourBuff {
		public:
			const char* javaClassName() const override;
			bool isInstanceOf(const char* javaClassName) const override;
			const messages::MessageClass* messageClass() const override;
		};

		class Flurry;
		class Focus;
		class Dash;
		class DragonKick;
		class Meditate;
	};

	// Java's instance initializer (:62-64): POSITIVE only.
	MonkEnergy();

	// Java: public float energy = 0; (:65)
	// Java: public int cooldown; (:66)
	float energy = 0.0f;
	int32_t cooldown = 0;

	// Java (:72-75).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;

	// Java (:77-90).
	bool act() override;
	// Java (:92-96).
	void detach() override;
	// Java (:98-106).
	spd::String desc() override;

	// Java (:147-171).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void gainEnergy(Mob enemy) (:173-...)
	void gainEnergy(mobs::Mob& enemy);

	// Java: public int energyCap() (:248-251)
	int32_t energyCap();

	// Java: public void abilityUsed(MonkAbility abil) (:253-273)
	void abilityUsed(MonkAbility& abil);

	// Java: public boolean abilitiesEmpowered(Hero hero) (:275-279)
	bool abilitiesEmpowered(hero::Hero& hero);

	// Java: public void processCombinedEnergy(Talent.CombinedEnergyAbilityTracker
	// tracker) (:281-288)
	void processCombinedEnergy(
		hero::talent::CombinedEnergyAbilityTracker& tracker);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// ---------------------------------------------------------------------------
// The nested ability classes, defined after MonkEnergy (each derives from
// MonkAbility, which is complete now).
// ---------------------------------------------------------------------------

// Java (:330-363): Flurry -- two quick unarmed attacks.
class MonkEnergy::MonkAbility::Flurry : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	bool usable(MonkEnergy& buff) override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
};

// Java (:365-460): Focus -- renews the FocusBuff.
class MonkEnergy::MonkAbility::Focus : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	bool usable(MonkEnergy& buff) override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;

	// Java (:441-460): FocusBuff.
	class FocusBuff;
};

// Java (:462-519): Dash -- teleport a short distance.
class MonkEnergy::MonkAbility::Dash : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
};

// Java (:521-583): DragonKick -- a heavy kick with knockback.
class MonkEnergy::MonkAbility::DragonKick : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;
};

// Java (:585-683): Meditate -- clears debuffs and recharges.
class MonkEnergy::MonkAbility::Meditate : public MonkEnergy::MonkAbility {
public:
	int32_t energyCost() override;
	void doAbility(hero::Hero& hero, std::optional<int32_t> target) override;

	// Java (:675-680): MeditateResistance.
	class MeditateResistance;

private:
	// The anonymous Actor Java schedules for the delayed recharge
	// (:648-662).
	class DelayedRecharge;
};

// Java (:441-460).
class MonkEnergy::MonkAbility::Focus::FocusBuff : public FlavourBuff {
public:
	FocusBuff();
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:675-680).
class MonkEnergy::MonkAbility::Meditate::MeditateResistance
	: public FlavourBuff {
public:
	MeditateResistance();
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// The delayed recharge actor (:648-662).
class MonkEnergy::MonkAbility::Meditate::DelayedRecharge
	: public Actor {
public:
	explicit DelayedRecharge(const spd::Ref<hero::Hero>& hero);

	// Filled in by doAbility: Java's Actor.remove(this).
	std::weak_ptr<Actor> self;

	bool act() override;
	const char* javaClassName() const override;

private:
	spd::Ref<hero::Hero> hero_;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
