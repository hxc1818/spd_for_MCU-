// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Terror (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Terror.java (75 lines): a NEGATIVE, announced FlavourBuff with a
//   20-turn DURATION, BuffIndicator.TERROR, the remaining-time fade, and
//     * public int object (:29) -- the id of the char the terror points at;
//       modelled through Buff::buffObject() as well (the -fno-rtti seam) and
//       saved under "object";
//     * ignoreNextHit (:62) + recover() (:64-73): pain shortens the terror
//       by 5 turns, or is ignored once.
//
// Mob's fleeing AI reads Terror through Char::buff(name) -- the dotted name,
// so no compile-time dependency exists between the two.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Terror : public FlavourBuff {
public:
	// Java: public int object = 0; (:29).
	int32_t object = 0;
	// Java: public boolean ignoreNextHit = false; (:62) -- NOT saved.
	bool ignoreNextHit = false;

	// Java: public static final float DURATION = 20f; (:33).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:35-38): NEGATIVE + announced.
	Terror();

	// Java (:40-50): object is written and read unconditionally.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	float iconFadePercent() override;

	// Java (:64-73).
	void recover();

	// Java's public `object` field through the type-erased seam.
	int32_t buffObject() const override;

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
