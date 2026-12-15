// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Succubus.java (199 lines)
//
// A demonic melee mob that blinks toward a target it can see, and whose touch
// either charms the victim or drains the charm back as healing/shield.
//
// PORTED IN FULL: the instance initializer (:55-69), damageRoll (:71-74),
// attackProc's charm/barrier bookkeeping (:76-108), getCloser/blink
// (:110-160), attackSkill (:162-165), drRoll (:167-170), createLoot
// (:172-180), the Charm immunity (:182-184) and the blink_cd save key
// (:186-198).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * Light -- Wave 22A delivers actors/buffs/Light.h alongside this wave;
//     viewDistance is Light.DISTANCE (6), exactly Java's field initialiser.
//   * ScrollOfTeleportation.appear -- the class is unported. Its headless-
//     observable effect is `ch.move(pos,false)` (Char.move already calls
//     Level.occupyCell); every other line is sprite/audio/camera VFX. The
//     helper in Succubus.cpp reproduces the move and refuses the VFX half
//     (the Golem.cpp precedent).
//   * CharSprite -- the sprite package is unported, so `sprite` is always
//     null. attackProc's showStatusWithIcon calls are VFX-only; a non-null
//     sprite refuses loudly and the null-sprite branch updates exactly the
//     gameplay state (HP, Barrier shield).
//   * Sample/Assets -- the CHARMS sound and the Speck heart emitter are
//     audio/visual only; the heroFOV read that gates them is skipped with
//     them.
//   * createLoot selects from Generator.Category.SCROLL's Java class list and
//     instantiates through the class registry: a selected scroll that is not
//     ported yet refuses loudly, exactly like Generator's own selection.
//
// C++ SHADOW, NOT AN OVERRIDE: Mob::getCloser(int) is non-virtual in the
// frozen Mob.h, so Succubus's Java override is a shadow here (the DM201.h
// note). Direct calls on a Succubus dispatch here; the Mob AI's own calls
// bind Mob's version.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Succubus : public Mob {
public:
	Succubus();

	const char* javaClassName() const override;

	// Java: private int blinkCooldown = 0; (:53). Private in Java; public
	// here because the unit test must read and set it (compare Guard's
	// chainsUsed).
	int32_t blinkCooldown = 0;

	// Java: @Override public int damageRoll() (:71-74)
	int32_t damageRoll() override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:76-108)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int attackSkill(Char target) (:162-165)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:167-170)
	int32_t drRoll() override;

	// Java: @Override protected boolean getCloser(int target) (:110-127) --
	// C++ SHADOW, NOT AN OVERRIDE (see the header note).
	bool getCloser(int target);

	// Java: @Override public Item createLoot() (:172-180)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:188-192)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:194-198)
	void restoreFromBundle(spd::Bundle& bundle) override;

private:
	// Java: private boolean blink(int target) (:129-160)
	bool blink(int target);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
