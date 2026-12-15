// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   EbonyMimic.java (121 lines)
//
// The black-chest mimic: while disguised (NEUTRAL) it keeps a hidden name and
// description and deals double damage on a surprise attack; it is always
// stealthy. Its prize is an extra random item on top of the Mimic's, and every
// equipable prize is guaranteed uncursed and at least +1.
//
// PORTED:
//   * the instance initializer (:46-48): MimicSprite$Ebony;
//   * name()/description() (:50-66) on the ported Messages layer;
//   * stealthy() (:68-71);
//   * damageRoll()'s doubled NEUTRAL roll (:88-95);
//   * generatePrize()'s extra item and the uncursing/upgrade loop
//     (:97-119).
//
// SEAMS / LIMITATIONS:
//   * stealthy() is a C++ SHADOW, not an override: frozen Mimic.h declares it
//     non-virtual (Mimic::stealthy()).
//   * Mimic::spawnAt(int, const char*, ...) still refuses this type: it was
//     written before EbonyMimic was ported and Mimic.cpp is not owned by this
//     batch. Direct construction and the class registry work.
//   * generatePrize() runs the real Generator draw; the final item effects go
//     through the ported Item/Weapon/Armor APIs.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class EbonyMimic : public Mimic {
public:
	EbonyMimic();

	const char* javaClassName() const override;

	// Java: @Override public String name() (:50-57)
	spd::String name() override;

	// Java: @Override public String description() (:59-66)
	spd::String description() override;

	// Java: @Override public boolean stealthy() (:68-71). C++ SHADOW of the
	// non-virtual Mimic::stealthy.
	bool stealthy();

	// Java: @Override public int damageRoll() (:88-95)
	int32_t damageRoll() override;

protected:
	// Java: @Override protected void generatePrize( boolean useDecks )
	// (:97-119)
	void generatePrize(bool useDecks) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
