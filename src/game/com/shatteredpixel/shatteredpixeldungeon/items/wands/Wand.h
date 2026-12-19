// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   Wand.java (893 lines)
// for the family base the generated wands build on:
//
//   * the fields (:82-97), the initializer (:99-103), actions()/execute()
//     (:105-127) up to the UI seam, tryToZap() (:150-164), the charge
//     arithmetic gainCharge()/charge()/updateLevel() (:181-203, :428-435),
//     level()/upgrade()/degrade() (:258-262, :346-386), identify()
//     (:264-273), setIDReady()/readyToIdentify() (:275-281), onHeroGainExp()
//     (:283-289), info()/statsDesc() (:291-318), isIdentified()/status()
//     (:332-344), onDetach()/stopCharging() (:246-256), random() (:546-567),
//     value() (:576-593), the save format (:595-635), reset() (:630-635) and
//     collisionProperties(int) (:637-640);
//   * the nested Charger buff (:801-892), with its recharge math;
//   * the nested PlaceHolder (:642-661).
//
// WHAT IS A LOUD STUB:
//   * onZap(Ballistica)/onHit() -- the wand effect SEAMS. onHit drops the
//     MagesStaff parameter (no wand body reads the staff) and the base body
//     refuses. A generated wand inherits these and documents it.
//   * staffFx( MagesStaff.StaffParticle& ) IS ported (Java :450-456) now that
//     MagesStaff::StaffParticle exists, and every concrete wand that overrides
//     it in Java now overrides the same particle signature (the old reduced
//     parameterless overload is gone).
//   * execute(ZAP) installs Java's zapper listener in GameScene's cell
//     selector; collect(Bag) is the real Java body (Bag and MagicalHolster
//     are ported); fx(Ballistica, Callback) draws the MagicMissile bolt when
//     the hero has a sprite and always plays the sound.
//   * wandProc() is ported (Java :209-244): every dependency
//     (TalismanOfForesight.CharAwareness, SoulMark, GuidingLight.Illuminated,
//     Talent.SearingLightCooldown, Blindness) is a registered buff.
//   * wandUsed()'s Charge-cleanup and talent tail is ported against the real
//     MagicCharge/ScrollEmpower/Barrier/tracker classes; only the sprite VFX
//     (the barrier status line, the Cleanse flare) is skipped headlessly.
//   * Charger::recharge() is ported (Regeneration, RingOfEnergy, Light
//     Reading and the Recharging buff are all real classes now).
//
// FIELD NAME MAP (Item.h's rule):
//   Java field                 C++ field             Java method
//   int collisionProperties    collisionProperties_  int collisionProperties(int)
//
// VIRTUAL-IN-INITIALIZER NOTE: Java's `maxCharges = initialCharges()` dispatches
// to a subclass override. C++ cannot dispatch virtually during base
// construction, so the field starts at Wand's own 2 (the base answer) and a
// subclass that overrides initialCharges() must refresh maxCharges in its own
// constructor. WandOfMagicMissile (the only override) is not generated.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
// staffFx() names MagesStaff::StaffParticle, and C++ can only name a nested
// type through its complete enclosing class (Java's Wand.java references
// MagesStaff.StaffParticle the same way).
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

class Wand : public Item {
public:
	const char* javaClassName() const override;

	// Java (:78).
	static constexpr const char* AC_ZAP = "ZAP";

	Wand();
	~Wand() override = default;

	// Java (:801-892): public class Charger extends Buff. Declared first so
	// the field below is the nested type, not a namespace-scope one.
	class Charger;

	// Java (:82-84).
	int32_t maxCharges = 2;
	int32_t curCharges = 2;
	float partialCharge = 0.0f;

	// Java (:86): protected Charger charger; -- the buff is Ref-owned.
	spd::Ref<Charger> charger;

	// Java (:88, :90-91).
	bool curChargeKnown = false;
	bool curseInfusionBonus = false;
	int32_t resinBonus = 0;

	// Java (:105-113).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:115-127): installs the zapper in GameScene's cell selector.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:129-136).
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:138): public abstract void onZap(Ballistica attack). Ballistica
	// is ported, so the signature is Java's and every concrete wand overrides
	// THIS one.
	virtual void onZap(const mechanics::Ballistica& bolt);

	// Java (:140): public abstract void onHit(MagesStaff, Char, Char, int); --
	// no wand body reads the staff, so the parameter is reduced away.
	virtual void onHit(actors::Char* attacker, actors::Char* defender,
	                   int32_t damage);

	// Java (:142-148).
	static float procChanceMultiplier(actors::Char& attacker);

	// Java (:150-164).
	bool tryToZap(actors::hero::Hero* owner, int32_t target);

	// Java (:166-179): starts the Charger when the container has an owner.
	bool collect(bags::Bag* container) override;

	// Java (:181-193).
	void gainCharge(float amt);
	void gainCharge(float amt, bool overcharge);

	// Java (:195-203).
	void charge(actors::Char* owner);
	void charge(actors::Char* owner, float chargeScaleFactor);

	// Java (:205-244).
	void wandProc(actors::Char& target, int32_t chargesUsed);
	static void wandProc(actors::Char& target, int32_t wandLevel,
	                     int32_t chargesUsed);

	// Java (:246-256).
	void onDetach() override;
	void stopCharging();

	// Java (:258-262).
	Item& level(int32_t value) override;

	// Java (:264-273).
	Item& identify(bool byHero) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::identify;

	// Java (:275-281).
	void setIDReady();
	bool readyToIdentify();

	// Java (:283-289).
	void onHeroGainExp(float levelPercent,
	                   actors::hero::Hero* hero) override;

	// Java (:291-314).
	spd::String info() override;
	virtual spd::String statsDesc();

	// Java (:320-330): each returns null in Java.
	virtual spd::String upgradeStat1(int32_t level);
	virtual spd::String upgradeStat2(int32_t level);
	virtual spd::String upgradeStat3(int32_t level);

	// Java (:238-248).
	bool isIdentified() override;
	// Java (:337-344).
	spd::String status() override;

	// Java (:346-356).
	int level() const override;

	// Java (:358-386).
	Item& upgrade() override;
	Item& degrade() override;

	// Java (:388-426).
	int buffedLvl() override;

	// Java (:428-431).
	void updateLevel();

	// Java (:433-435).
	virtual int initialCharges();

	// Java (:437-439).
	virtual int chargesPerCast();

	// Java (:441-448): public void fx( Ballistica bolt, Callback callback ).
	// The bolt animation is real when the hero has a sprite (MagicMissile is
	// ported); headless, the callback runs synchronously so the effect is
	// still applied. Every wand that overrides fx() in Java overrides THIS
	// signature.
	virtual void fx(const mechanics::Ballistica& bolt,
	                const spd::Ref<com::watabou::utils::Callback>& callback);

	// Port-only reduced seam: WildMagic.cpp (outside this lane's files) still
	// calls fx() with no arguments.
	// TODO(Wave 58 lane C): migrate WildMagic::zapWand to fx(bolt, callback)
	// and delete this overload.
	virtual void fx();

	// Java (:450-456): public void staffFx( MagesStaff.StaffParticle particle )
	// -- white, semi-transparent, one-second particles radiating from the
	// staff tip. Concrete wands override this with their own colour/behaviour.
	virtual void staffFx(weapon::melee::MagesStaff::StaffParticle& particle);

	// Java (:450-456).
	void wandUsed();

	// Java (:546-567).
	Item& random() override;

	// Java (:576-593).
	int value() override;

	// Java (:603-635).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	void reset() override;

	// Java (:637-640).
	int collisionProperties(int32_t target);

	// Java (:642-661): public static class PlaceHolder extends Wand.
	class PlaceHolder;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:97): protected int collisionProperties = Ballistica.MAGIC_BOLT;
	int32_t collisionProperties_ = mechanics::Ballistica::MAGIC_BOLT;

	// Java's `curUser.sprite.parent` MagicMissile.boltFromChar(...) plus
	// Sample.INSTANCE.play(sound): the shared body of fx() and its overrides.
	// With no hero sprite the bolt cannot be drawn and the callback runs now
	// (a null callback is Java's MagicMissile null guard, not an error).
	void fxBolt(int type, const mechanics::Ballistica& bolt,
	            const spd::Ref<com::watabou::utils::Callback>& callback,
	            const char* sound);

	// Java (:663-799): protected static CellSelector.Listener zapper.
	class Zapper;
	static spd::Ref<Zapper> zapper();

private:
	// Java (:93-95): private float usesLeftToID / availableUsesToID.
	float usesLeftToID = 10.0f;
	float availableUsesToID = 5.0f;
};

// Java (:642-661). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined.
class Wand::PlaceHolder : public Wand {
public:
	PlaceHolder();

	// Java (:649-651): item instanceof Wand.
	bool isSimilar(const Item& item) const override;

	// Java (:654-655).
	void onZap(const mechanics::Ballistica& bolt) override;
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:658-660).
	spd::String info() override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:801-892). The Java inner class has an implicit Wand reference; C++
// has none, so it is explicit (`wand_`).
class Wand::Charger : public actors::buffs::Buff {
public:
	explicit Charger(Wand& wand);

	bool attachTo(actors::Char& target) override;
	bool act() override;

	Wand& wand();

	void gainCharge(float charge);

	// The -fno-rtti identity Java's `buffs(Wand.Charger.class)` lookups need:
	// Char::buffs(name) matches through isInstanceOf, and Char::buff(name)
	// compares javaClassName. The save registry still cannot construct a
	// Charger (a non-static inner class needs its enclosing Wand, exactly like
	// Java's Reflection), so it is not SPD_REGISTER_CLASS'd.
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java private; public here because the enclosing class has no access to a
	// nested class's private members in C++.
	void setScaleFactor(float value);

	float scalingFactor = 0.875f;

private:
	void recharge();

	Wand* wand_ = nullptr;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
