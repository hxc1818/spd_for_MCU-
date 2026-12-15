// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   CrystalMimic.java (206 lines)
//
// A Mimic disguised as a crystal chest. It reads its prize to describe
// itself, steals from the hero instead of dealing bonus damage, gains Haste
// when revealed, and runs away with its own Fleeing state that can destroy
// itself once it is out of sight.
//
// PORTED (logic identical):
//   * the instance initializer's sprite and the FLEEING state swap
//     (:52-56);
//   * name()/description()'s NEUTRAL branch (:58-93), including the
//     Artifact/Ring/Wand prize sniffing and the Messages format arguments;
//   * damageRoll()'s temporary ENEMY alignment around super.damageRoll()
//     (:95-106);
//   * stopHiding()'s FLEEING state, Haste (2 turns when attacking, 1
//     otherwise) and the hero-FOV announcement (:108-124);
//   * attackProc()'s branch structure (:126-146), with the candidate-cell
//     scan real and the teleport guarded;
//   * generatePrize()'s guaranteed-uncursed loop (:176-183);
//   * the Fleeing inner class (:185-204): escaped()'s sight/distance test and
//     nowhereToRun()'s extra spend.
//
// GUARDED (unported dependencies; each site in the .cpp names its Java
// lines): MimicTooth.stealthyMimics() (no hero -> Java's false; with a
// hero the trinket is unported), Belongings::randomUnequipped() and the
// quickslot/GLog/Honeypot tail of steal(), ScrollOfTeleportation.appear(),
// CharSprite.idle()/killAndErase(), GLog, CellEmitter/Speck and Sample.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace hero {
class Hero;
}  // namespace hero

namespace mobs {

class CrystalMimic : public Mimic {
public:
	CrystalMimic();

	const char* javaClassName() const override;

	// Java: private class Fleeing extends Mob.Fleeing (:185-204). The Java
	// inner class reads the outer instance; the port stores it.
	class Fleeing : public Mob::Fleeing {
	public:
		explicit Fleeing(CrystalMimic& mimic)
			: Mob::Fleeing(mimic), mimic_(mimic) {}

	protected:
		void escaped() override;
		void nowhereToRun() override;

	private:
		CrystalMimic& mimic_;
	};

	// Java: @Override public String name() (:58-65)
	spd::String name() override;

	// Java: @Override public String description() (:67-93)
	spd::String description() override;

	// Java: @Override public int damageRoll() (:95-106)
	int32_t damageRoll() override;

	// Java: public void stopHiding() (:108-124)
	void stopHiding() override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:126-146)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: protected void steal( Hero hero ) (:148-174)
	void steal(hero::Hero* hero);

	// Java's Fleeing inner class spends through the outer instance
	// (spend(-TICK), :201). Char::spend is protected, so the outer class
	// exposes this one call; it has no other caller.
	void spendForFleeing(float time);

protected:
	// Java: @Override protected void generatePrize(boolean useDecks)
	// (:176-183)
	void generatePrize(bool useDecks) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
