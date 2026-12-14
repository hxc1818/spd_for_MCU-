// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ShieldBuff (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ShieldBuff.java (123 lines): the abstract base for temporary HP
// shields.
//
//   * the shield pool (private `shielding`, renamed shielding_ because the
//     accessor keeps Java's name), setShield/incShield/decShield/delay and
//     absorbDamage (which detaches the buff at zero when detachesAtZero);
//   * attachTo/detach flip Char::needsShieldUpdate so Char::shielding()
//     re-caches;
//   * processDamage(Char, int, Object): sorts the target's ShieldBuffs by
//     descending shieldUsePriority and drains them in that order. Java's
//     Collections.sort is stable; std::stable_sort preserves it. The `src
//     instanceof Hunger` test uses Char::DamageSource.
//   * the Hero PROVOKED_ANGER talent hook: the talent is exactly level 0 in
//     this build (no talent state can exist), so the tracker is never
//     affected; the guard refuses if a talent-capable hero ever appears
//     without the tracker being ported.
//
// The save keys are Java's: "shielding".
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class ShieldBuff : public Buff {
public:
	bool attachTo(Char& target) override;
	void detach() override;

	// Java: public int shielding() (:43-45)
	virtual int shielding();

	// Java (:47-55)
	virtual void setShield(int shield);
	virtual void incShield();
	virtual void incShield(int amt);
	// doesn't add shield, but postpones it deteriorating
	virtual void delay(float value);
	virtual void decShield();
	virtual void decShield(int amt);

	// Java: public int absorbDamage(int dmg) (:70-82) -- returns the damage
	// left over after the shield.
	virtual int absorbDamage(int dmg);

	// Java: public static int processDamage(Char target, int damage,
	// Object src) (:84-110)
	static int processDamage(Char& target, int damage,
	                         const Char::DamageSource& src);

	// Java (:112-123)
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: private int shielding; (:32) -- trailing underscore: the method
	// named shielding() exists.
	int shielding_ = 0;

	// higher priority shielding buffs are consumed first if multiple exist
	// currently we have the following:
	// 2: relatively weak and short term shields like blocking buff
	// 1: larger but still short-term shields from Cleric's ascended form
	// 0: everything else, mostly the various sources of generic barrier
	int shieldUsePriority = 0;
	bool detachesAtZero = true;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
