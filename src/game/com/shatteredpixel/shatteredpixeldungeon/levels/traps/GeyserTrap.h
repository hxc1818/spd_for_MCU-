// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GeyserTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GeyserTrap.java (151 lines)
//
// PORTED:
//   * the instance initializer (:46-49): color = TEAL, shape = DIAMOND;
//   * the public fields (:51-52): centerKnockBackDirection = -1 and source
//     (Java `Object source = this`);
//   * the water flood and fire extinguishing (:59-73): the distance-2 map over
//     non-solid cells, the `distance == 2 && Random.Int(3) > 0` random ring,
//     the always-flooded `distance < 2` core, Level::setCellToWater(true, i)
//     and Fire.clear(i);
//   * the NEIGHBOURS8 char scan (:75-105) up to the knock-back: the Mob hazard
//     tracker, the FIERY damage with its 0.67 factor and immunity check, and
//     the Burning buff detach;
//   * the centre char branch (:107-149) up to the same point: the hazard
//     tracker, the hero's hazard-avoiding candidate directions, the non-hero
//     random NEIGHBOURS8 direction, and the FIERY damage;
//   * the class identity and Messages chain;
//   * SPD_REGISTER_CLASS for the registry.
//
// GUARDED (unported dependencies; each site in the .cpp names its Java lines):
//   * WandOfBlastWave.throwChar(), the actual knock-back, is unported. The
//     Ballistica trajectories that feed it ARE built (both the "extend past the
//     target" one and the centre MAGIC_BOLT one), so the refusal happens at the
//     throw itself.
//
// SKIPPED:
//   * Splash.at(...) and Sample.INSTANCE.play(Assets.Sounds.GAS) (:56-57) --
//     VFX/audio only, no headless state.
//
// REPRESENTATION
//   * Java's `Object source` only ever holds `this` here and is used for an
//     identity test (`source == this`) plus the throwChar argument. The port
//     has no common Object root, so it is a const void* initialised to `this`;
//     throwChar (which consumes it) is unported.
//
// Java indexes Dungeon.level.solid/avoid and PathFinder.distance unchecked; the
// port reproduces the exceptions explicitly where a std::vector index would be
// undefined behaviour.
//
// The class registers itself by hand in GeyserTrap.cpp, so the generated save
// registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class GeyserTrap : public Trap {
public:
	// Java's instance initializer (:46-49).
	GeyserTrap();

	// Java: @Override public void activate() (:54-150).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public int centerKnockBackDirection = -1; (:51)
	int centerKnockBackDirection = -1;
	// Java: public Object source = this; (:52) -- see the header note.
	const void* source = nullptr;

private:
	// Java: `source == this`. The field is Java's Object identity test.
	bool sourceIsThis() const;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
