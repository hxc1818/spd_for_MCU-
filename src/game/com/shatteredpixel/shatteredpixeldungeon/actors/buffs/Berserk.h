// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Berserk (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Berserk.java (376 lines): the Warrior's Berserk state. A POSITIVE
//   ShieldBuff (never detaching at zero, lowest shield-use priority) that
//   builds `power` from damage taken, can turn into a BERSERK shield burst,
//   and recovers afterwards. The three-phase State machine, the shield
//   multiplier, the power/level/turn recovery and the save format are Java's.
//
// PORTED: the State machine in act(), detach(), berserking(), the private
// startBerserking()'s state/Shield bookkeeping, currentShieldBoost(),
// maxShieldBoost(), damage(int), recover(float), enchantFactor(),
// damageFactor(), the icon fade/text and name()/desc(), doAction()'s seal
// check, and every save key.
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator (setAction/clearAction/refresh) and
//     BuffIndicator.refreshHero() are unported UI; actionIcon and
//     secondaryVisual are omitted with it.
//   * SpellSprite.show, Sample playback and the sprite status line are
//     visual/audio only.
//   * Dungeon.fail(this) (the hero died for real) is unported: the death tail
//     refuses loudly after Char::die() ran.
//   * GLog.w(Messages.get(this, "no_seal")) in doAction() is UI; skipped.
//   * icon() uses BuffIndicator.BERSERK (40), which ui/BuffIndicator.h does
//     not carry yet (READ-ONLY in this wave); the port returns NONE.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Berserk : public ShieldBuff {
public:
	// Java: private enum State { NORMAL, BERSERK, RECOVERING } (:64-66).
	// Public here so the save code's name table can live in the .cpp and
	// tests can pin the round-trip.
	enum class State { NORMAL, BERSERK, RECOVERING };

	// Java: private static final float LEVEL_RECOVER_START = 4f; (:71)
	static constexpr float LEVEL_RECOVER_START = 4.0f;
	// Java: private static final int TURN_RECOVERY_START = 100; (:74)
	static constexpr int32_t TURN_RECOVERY_START = 100;
	// Java: the State.values() names, in declaration order (Bundle).
	static const char* const STATE_NAMES[3];

	// Java's instance initializer (:47-53).
	Berserk();

	// Java: public int powerLossBuffer = 0; (:76)
	int32_t powerLossBuffer = 0;

	// Java (:79-107).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:109-167).
	bool act() override;
	// Java (:169-175).
	void detach() override;

	// Java: public float enchantFactor(float chance) (:177-179)
	float enchantFactor(float chance);
	// Java: public float damageFactor(float dmg) (:181-183)
	float damageFactor(float dmg);
	// Java: public boolean berserking() (:185-195)
	bool berserking();

	// Java: public int currentShieldBoost() (:215-233)
	int32_t currentShieldBoost();
	// Java: public int maxShieldBoost() (:236-242)
	int32_t maxShieldBoost();

	// Java: public void damage(int damage) (:244-253). NOT an override of
	// Char::damage -- Buff does not inherit Char; it is Java's own single-int
	// method on the buff.
	void damage(int32_t damage);
	// Java: public void recover(float percent) (:255-264)
	void recover(float percent);

	// Java (:266-269) / (:329-376).
	spd::String actionName();
	spd::String name() override;
	spd::String desc() override;

	// Java: public void doAction() (:301-309).
	void doAction();

	// Java (:311-314).
	int32_t icon() override;
	// Java (:316-327).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:336-350) / (:352-364).
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:68-76).
	State state = State::NORMAL;
	float levelRecovery = 0.0f;
	int32_t turnRecovery = 0;
	float power = 0.0f;

	// Java: private void startBerserking() (:197-213).
	void startBerserking();
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
