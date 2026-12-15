// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100 (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DM100.java (130 lines)
//
// An electric, inorganic mob that loots scrolls and zaps at range with a
// magical bolt.
//
// PORTED IN FULL: the instance initializer (:44-58), damageRoll (:60-63),
// attackSkill (:65-68), drRoll (:70-73).
//
// WIRED IN WAVE 20: Ballistica is ported (mechanics/Ballistica), so
// canAttack's bolt-reach disjunct (:78) and doAttack's MAGIC_BOLT collision
// test (:87-88) are evaluated exactly. The zap branch (:92-127) is ported up
// to its unported sprite/VFX and hero-death tails, each documented and loudly
// guarded in DM100.cpp.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DM100 : public Mob {
public:
	DM100();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:60-63)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:65-68)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:70-73)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:75-79).
	// super.canAttack(enemy) || the MAGIC_BOLT trajectory reaching enemy.pos.
	bool canAttack(Char* enemy) override;

	// Java: @Override protected boolean doAttack(Char enemy) (:84-128).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; this hides it. Direct calls on a DM100 (and tests) bind
	// here, exactly like Mob::fixTime's documented shadow of Actor::fixTime.
	// Adjacent targets and targets the bolt cannot reach delegate to
	// Mob::doAttack; a reached target is zapped (see DM100.cpp for the
	// unported sprite/VFX and hero-death tails).
	bool doAttack(Char* enemy);

private:
	// Java: private static final float TIME_TO_ZAP = 1f; (:42)
	static constexpr float TIME_TO_ZAP = 1.0f;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
