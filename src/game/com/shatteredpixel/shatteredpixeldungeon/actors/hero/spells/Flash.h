// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Flash (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Flash.java (84 lines)
//
// PORTED:
//   * INSTANCE, icon() (:38-41), chargeUse() (:43-50), canCast() (:52-57),
//     targetingFlags() = -1 (:59-62) and onTargetSelected() (:64-83): the
//     solid/unexplored/range validation and the teleport + spendAndNext +
//     onSpellCast sequence.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 60 with a comment.
//   * AscendedForm$AscendBuff is unported. Its class can still be queried by
//     name (a Buff is a Bundlable), but its flashCasts field cannot be read,
//     so the branches that read or increment it refuse loudly.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog warning text;
//   * AscendedForm$AscendBuff.flashCasts.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class Flash extends TargetedClericSpell (:34).
class Flash : public TargetedClericSpell {
public:
	// Java: public static Flash INSTANCE = new Flash(); (:36).
	static Flash& INSTANCE;

	Flash() = default;
	~Flash() override = default;

	// Java (:38-41).
	int32_t icon() override;

	// Java (:43-50).
	float chargeUse(Hero& hero) override;

	// Java (:52-57).
	bool canCast(Hero& hero) override;

	// Java (:59-62).
	int32_t targetingFlags() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:64-83).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
