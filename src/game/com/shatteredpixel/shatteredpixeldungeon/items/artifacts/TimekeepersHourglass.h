// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// TimekeepersHourglass (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/TimekeepersHourglass.java (545 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:60-70): levelCap 5, charge = chargeCap =
//     5 + level(), ACTIVATE default action;
//   * resetForTrinity() (:72-76) -- Artifact.resetForTrinity is not declared by
//     this build's Artifact.h, so its exact body runs here (the EtherealChains
//     rule), then the charge override;
//   * actions() (:83-93), execute(ACTIVATE) (:95-153) with the deactivate
//     branch and the two WndOptions choices as onSelectActivateOption(),
//     activate() (:155-160), doUnequip() (:162-172);
//   * passiveBuff() (:174-177), charge() (:179-192), upgrade() (:194-203),
//     desc() (:205-218);
//   * the Bundle pair (:221-249) with Java's exact "sandbags"/"buff" keys;
//   * hourglassRecharge::act() (:251-281): the
//     1/(90 - (chargeCap-charge)*3) curve, the recharge multiplier, the
//     rollover, the cursed Random.Int(10) hero spend, the TICK;
//   * timeStasis (:283-348): the initializer (POSITIVE, BUFF_PRIO-3), the
//     attach (dispel, 5*usedCharge spend, hunger satisfaction, charge spend,
//     invisible/paralysed counts, next, observe), act() detach, the detach
//     counters/observe and fx();
//   * timeFreeze (:350-498): POSITIVE, turnsToCost 2f, processTime()'s exact
//     float accounting, setDelayedPress()/triggerPresses()/disarmPresses(),
//     detach() (which triggers the presses and advances the target), the
//     icon surface, desc() and the "presses"/"turnsToCost" Bundle pair;
//   - sandBag (:500-542): doPickUp() upgrading the carried hourglass (with
//     the Statistics bookkeeping), value() 30, isUpgradable() false and
//     isIdentified() true.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently
// dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the hourglass in the misc slot.
//   * WndOptions (:113-151) is UI-only: execute(ACTIVATE) refuses when a
//     GameScene exists; onSelectActivateOption(index) is the option body.
//   * Sample audio, GLog lines, Catalog.setSeen/countUses, GameScene.pickUp,
//     CharSprite state changes and Emitter.freezeEmitters are UI/audio/
//     statistics work, each skipped with a comment at its call site.
//   * Dungeon.observe() is a loud stub unless a test hook is installed.
//   * Rotberry is unported: disarmPresses() tests it by dotted name through
//     Plant::isInstanceOf, so the "keep the Rotberry" branch can never match
//     today (no Rotberry object exists); every other plant is uprooted.
//   * Plant IS ported (its trigger() is itself a loud stub); Trap IS ported.
//   * The anonymous Actor that triggerPresses() schedules is a file-local
//     class; it has Java's VFX priority and runs the plant/trap triggers.
//   * Hunger IS ported, so timeStasis satisfies it for real.
//   * Hero::next() is a C++ shadow of the non-virtual Actor::next(); the
//     helper reproduces Java's dynamic dispatch (Hero's guard when the target
//     is a Hero, Actor's body otherwise).
//
// NAME COLLISION: actors::buffs::TimeStasis is a DIFFERENT class with the same
// simple name. The nested one stays TimekeepersHourglass::timeStasis and never
// imports the buff one.
//
// FIELD NAME MAP:
//   Java field          C++ field          reason
//   Buff activeBuff     activeBuff_        inherited from Artifact (Artifact.h)
//   int charge          charge_            inherited from Artifact (Artifact.h)
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

// Java: public class TimekeepersHourglass extends Artifact (:58).
class TimekeepersHourglass : public Artifact {
public:
	// Java (:78): public static final String AC_ACTIVATE = "ACTIVATE";
	static constexpr const char* AC_ACTIVATE = "ACTIVATE";

	TimekeepersHourglass();
	~TimekeepersHourglass() override = default;

	// Java (:251-281) / (:283-348) / (:350-498) / (:500-542). Declared first
	// so the members below name the nested types; defined after the class.
	class hourglassRecharge;
	class timeStasis;
	class timeFreeze;
	class sandBag;

	// Java (:81): public int sandBags = 0;
	int32_t sandBags = 0;

	// Java (:72-76). Artifact.resetForTrinity is not declared by Artifact.h;
	// its exact body is inlined in the .cpp.
	void resetForTrinity(int32_t visibleLevel);

	// Java (:83-93).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:95-153).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:155-160).
	void activate(actors::Char* ch) override;

	// Java (:162-172).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:174-177).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:179-192).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:194-203).
	Item& upgrade() override;

	// Java (:205-218).
	spd::String desc() override;

	// The WndOptions choice body (:120-149): 0 = stasis, 1 = freeze.
	void onSelectActivateOption(int32_t index);

	// Java (:224-249).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:251-281), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`hourglass_`), set by
// TimekeepersHourglass::passiveBuff().
class TimekeepersHourglass::hourglassRecharge
	: public Artifact::ArtifactBuff {
public:
	TimekeepersHourglass* hourglass_ = nullptr;

	// Java (:253-279).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:283-348), out of line; `hourglass_` is the implicit outer reference.
// NOT actors::buffs::TimeStasis -- same simple name, different class.
class TimekeepersHourglass::timeStasis : public Artifact::ArtifactBuff {
public:
	// Java's instance initializer (:285-288).
	timeStasis();

	TimekeepersHourglass* hourglass_ = nullptr;

	// Java (:290-323).
	bool attachTo(actors::Char& ch) override;

	// Java (:325-329).
	bool act() override;

	// Java (:331-338).
	void detach() override;

	// Java (:340-347).
	void fx(bool on) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:350-498), out of line; `hourglass_` is the implicit outer reference.
class TimekeepersHourglass::timeFreeze : public Artifact::ArtifactBuff {
public:
	// Java's instance initializer (:352-355): { type = buffType.POSITIVE; }
	timeFreeze();

	TimekeepersHourglass* hourglass_ = nullptr;

	// Java (:473-474): private static final String PRESSES/TURNSTOCOST.
	// Public here: C++ nested classes do not grant the enclosing class access
	// to their private members, and TimekeepersHourglass::restoreFromBundle()
	// reads PRESSES exactly like Java's outer class may.
	static constexpr const char* PRESSES = "presses";
	static constexpr const char* TURNSTOCOST = "turnsToCost";

	// Java (:356): float turnsToCost = 2f;
	float turnsToCost = 2.0f;

	// Java (:358): ArrayList<Integer> presses = new ArrayList<>();
	spd::ArrayList<int32_t> presses;

	// Java (:360-376).
	void processTime(float time);

	// Java (:378-381).
	void setDelayedPress(int32_t cell);

	// Java (:383-407).
	void triggerPresses();

	// Java (:409-422).
	void disarmPresses();

	// Java (:424-431).
	void detach() override;

	// Java (:433-446).
	void fx(bool on) override;

	// Java (:448-471).
	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:476-497).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:500-542): public static class sandBag extends Item.
class TimekeepersHourglass::sandBag : public items::Item {
public:
	// Java (:506-526).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:528-531).
	int value() override;

	// Java (:533-536).
	bool isUpgradable() override;

	// Java (:538-541).
	bool isIdentified() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
