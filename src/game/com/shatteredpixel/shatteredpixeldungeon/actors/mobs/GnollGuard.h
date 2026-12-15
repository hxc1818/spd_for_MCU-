// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GnollGuard.java (164 lines)
//
// A spear-wielding gnoll guard of the Blacksmith's Mining level. It hits from
// two tiles away through open space, and while a linked GnollSapper lives it
// takes a quarter damage (and a quarter incoming DOT) and wanders toward the
// sapper instead of at random.
//
// PORTED:
//   * the instance initializer (:37-50): HP 35, defenseSkill 15, EXP 7,
//     maxLvl -2, Spear loot at 10%, the Wandering state object;
//   * linkSapper/hasSapper/loseSapper (:54-74);
//   * damage()'s sapper quartering (:76-80);
//   * incomingDOT()'s cached quartering (:82-92);
//   * damageRoll's ranged/melee split (:94-101);
//   * attackProc (:103-110), attackSkill (:112-115), drRoll (:117-120);
//   * canAttack's two-way projectile check (:122-128);
//   * description() (:130-137);
//   * the "sapper_id" save key (:139-151);
//   * the Wandering inner class (:153-162).
//
// SEAMS / LIMITATIONS:
//   * incomingDOT() is a C++ SHADOW, not an override: frozen Char.h declares
//     it non-virtual. Direct calls on a GnollGuard dispatch here.
//   * attackProc's GLog.n warning (:107) is unported notification text; it is
//     skipped with a SEAM comment.
//   * description() cannot call Mob's description(): Mob::description() is a
//     loud refusal in the port, and its Java body is exactly
//     Messages.get(this, "desc"), inlined here on the ported Messages layer.
//   * linkSapper/loseSapper's GnollGuardSprite calls are visual; with the
//     headless null sprite they are skipped, a real sprite refuses.
//   * loot = Spear.class: Spear is not ported, so the dotted name is stored
//     and createLoot() reaches the registry's loud refusal.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GnollSapper;

class GnollGuard : public Mob {
public:
	GnollGuard();

	const char* javaClassName() const override;

	// Java: private int sapperID = -1; (:52). Public for the test.
	int32_t sapperID = -1;

	// Java: public void linkSapper( GnollSapper sapper) (:54-59)
	void linkSapper(GnollSapper* sapper);

	// Java: public boolean hasSapper() (:61-65)
	bool hasSapper();

	// Java: public void loseSapper() (:67-74)
	void loseSapper();

	// Java: @Override public void damage(int dmg, Object src) (:76-80)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int incomingDOT() (:82-92). C++ SHADOW of the
	// non-virtual Char::incomingDOT.
	int32_t incomingDOT();

	// Java: @Override public int damageRoll() (:94-101)
	int32_t damageRoll() override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:103-110)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int attackSkill( Char target ) (:112-115)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:117-120)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:122-128)
	bool canAttack(Char* enemy) override;

	// Java: @Override public String description() (:130-137)
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:141-145)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:147-151)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public class Wandering extends Mob.Wandering (:153-162)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(GnollGuard& g) : Mob::Wandering(g), guard_(g) {}

		int32_t randomDestination() override;

	private:
		GnollGuard& guard_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
