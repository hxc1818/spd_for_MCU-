// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Paralysis (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Paralysis.java (156 lines): a NEGATIVE, announced FlavourBuff with
//   a 10-turn DURATION. Attaching increments Char::paralysed, detaching
//   decrements it again (:43-74), and damage can break the effect early
//   through the nested ParalysisResist buff (:92-154):
//     * processDamage() accumulates damage in the resist buff and compares
//       two Random.NormalIntRange draws (damage left vs. HP left, :60);
//     * ParalysisResist acts after its target, decays its stored damage by
//       10% per turn once the paralysis is gone, and exposes Paralysis as an
//       immunity for exactly the one turn after a resist (:123-136).
//
// BASE-CLASS NOTE: Buff::resistances()/immunities() and Actor::actPriority()
// were made virtual in this batch. Java dispatches the inner class's
// overrides through the base types (Char::isImmune, the scheduler); a
// non-virtual C++ declaration would silently ignore them.
//
// NOT PORTED: fx(boolean) -- CharSprite.State.PARALYSED. Refuses loudly when
//   Java would touch the sprite.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Paralysis : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:36).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:38-41): NEGATIVE + announced.
	Paralysis();

	bool attachTo(Char& target) override;

	// Java (:53-67): damage may break the paralysis.
	void processDamage(int32_t damage);

	void detach() override;

	int32_t icon() override;
	float iconFadePercent() override;
	void fx(bool on) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public static class ParalysisResist extends Buff (:92-154).
	class ParalysisResist : public Buff {
	public:
		// Java's instance initializer (:94-96): POSITIVE only.
		ParalysisResist();

		// Java (:98-107): always acts right after its target.
		int32_t actPriority() const override;

		bool act() override;

		// Java (:123-127): flag + reschedule right after the target's next
		// action.
		void processJustResisted();

		// Java (:129-136): Paralysis is an immunity for one turn.
		spd::ArrayList<spd::String> immunities() const override;

		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		// Java: private int damage; (:109) / private boolean justResisted;
		// (:110). The outer class reads and writes both, as Java's nested
		// class access allows.
		friend class Paralysis;
		int32_t damage = 0;
		bool justResisted = false;
	};
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
