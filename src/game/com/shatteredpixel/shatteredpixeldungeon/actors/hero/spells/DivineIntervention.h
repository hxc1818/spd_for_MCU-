// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. DivineIntervention (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/DivineIntervention.java (125 lines)
//
// PORTED:
//   * INSTANCE, icon() (:44-47), chargeUse() = 5 (:49-52) and canCast()
//     (:54-60) up to the unported AscendBuff fields;
//   * onCast() (:62-85): DivineShield on every other ALLY, its
//     spendAndNext/onSpellCast sequence, then the Ascended Form tail;
//   * desc() (:87-92);
//   * the nested DivineShield (:94-124): shieldUsePriority = 1, act()'s
//     detach-when-Ascended-Form-is-gone, shielding()'s same gate.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 58 with a comment.
//   * AscendedForm$AscendBuff is unported. Its class is queried by name (a
//     Buff is a Bundlable); its spellCasts/flashCasts/divineInverventionCast
//     fields cannot be read, so those branches refuse loudly.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Sample/Assets audio, Flare VFX and hero.sprite.operate();
//   * AscendedForm$AscendBuff's fields in canCast()/chargeUse()/onCast().
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class DivineIntervention extends ClericSpell (:40).
class DivineIntervention : public ClericSpell {
public:
	// Java (:94-124): public static class DivineShield extends ShieldBuff.
	class DivineShield : public buffs::ShieldBuff {
	public:
		// Java's instance initializer (:96-98): shieldUsePriority = 1.
		DivineShield();

		// Java (:100-109).
		bool act() override;

		// Java (:111-117).
		int shielding() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static DivineIntervention INSTANCE (:42).
	static DivineIntervention& INSTANCE;

	DivineIntervention() = default;
	~DivineIntervention() override = default;

	// Java (:44-47).
	int32_t icon() override;

	// Java (:49-52).
	float chargeUse(Hero& hero) override;

	// Java (:54-60).
	bool canCast(Hero& hero) override;

	// Java (:62-85).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:87-92).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
