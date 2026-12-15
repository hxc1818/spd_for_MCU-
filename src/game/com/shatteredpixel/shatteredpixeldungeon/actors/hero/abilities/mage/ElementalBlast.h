// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.ElementalBlast (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/mage/ElementalBlast.java (469 lines)
//
// WHAT THIS IS: the Mage's Elemental Blast armor ability: a 360-degree
// ConeAOE whose per-cell effect depends on the wand imbued in the MagesStaff.
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 35), talents() and the Messages
//     identity seams;
//   * desc(): the GameScene branch (seam: GameScene::scene != nullptr, the
//     -fno-rtti stand-in for `Game.scene() instanceof GameScene`), the staff
//     lookup, the wand-specific "eleblast_desc", the generic fallback and the
//     "cost" line;
//   * activate()'s aim direction selection (the cardinal direction with the
//     most space), the MagesStaff/wandClass lookup, the no-staff early
//     return, the AOE size, the wand-specific Ballistica properties, the
//     ConeAOE construction, the Effect Multiplier, and the per-cell effects
//     that are representable: Fireblast's door/Freezing/Fire work, Frost's
//     Fire clear, Prismatic Light's mapping/discovery and Regrowth's grass.
//     The damage-factor table is ported as a name-keyed lookup.
//
// LOUD STUBS / SKIPPED:
//   * the MagicMissile ray/zap animations: noosa effects are unported; the
//     callback body runs inline (WandOfBlastWave's Pushing precedent).
//   * the per-cell damage line calls Hero.heroDamageIntRange, which is not
//     ported: activate() refuses there. Everything after it in the callback
//     (per-wand char effects, self effects, Reactive Barrier, spendAndNext)
//     is therefore unreachable and documented in the .cpp.
//   * hero.sprite.operate, Sample audio and the armor.charge/updateQuickslot
//     pair (ClassArmor unported) are not represented; the armor refusal is
//     deferred to the end of the ported statements.
//   * the effectTypes map is visual-only (MagicMissile constants) and is not
//     represented.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace mage {

// Java: public class ElementalBlast extends ArmorAbility
// (ElementalBlast.java:90).
class ElementalBlast : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 35f; } (:126-128).
	ElementalBlast();

	// Java (:443-458).
	spd::String desc() override;

	// Java (:465-468).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:130-441). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
