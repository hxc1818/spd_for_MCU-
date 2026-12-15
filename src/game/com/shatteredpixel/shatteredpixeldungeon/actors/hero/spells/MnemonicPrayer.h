// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MnemonicPrayer (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/MnemonicPrayer.java (197 lines)
//
// PORTED:
//   * INSTANCE, icon() (:70-73), targetingFlags() = STOP_TARGET (:75-78),
//     canCast()'s talent gate (:80-83), desc() (:193-195);
//   * onTargetSelected() (:85-123): the target/FOV validation, the extension
//     formula, affectChar(), the Life-Link duplication and the hero turn;
//   * affectChar() (:125-191): every branch of the positive list (FlavourBuff
//     prolongation by class name, AdrenalineSurge, ArcaneArmor,
//     ArtifactRecharge, Barkskin, FireImbue, GreaterHaste, Healing, ToxicImbue,
//     WellFed, AquaHealing, ChallengeArena, ShieldBuff, ConservedDamage,
//     Sungrass.Health) and of the negative list (FlavourBuff, Bleeding,
//     Burning, Corrosion, Dread, Ooze, Poison, Viscosity.DeferedDamage), the
//     exclusion set, and the mnemonicExtended flag.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 53 with a comment.
//   * `b instanceof FlavourBuff` then `Buff.affect(ch, b.getClass(), ext)`:
//     the class is the buff's own javaClassName(), and Buff::prolong<FlavourBuff>
//     is the same reuse-then-postpone path (the object already exists).
//   * PowerOfMany is unported, so getPoweredAlly() is the Java body: a scan
//     for PowerOfMany$PowerBuff by name.
//   * The exclusion list tests `b instanceof X` through the ported
//     isInstanceOf() chain; the two unported ability buffs can only appear as
//     test doubles, and their names still match.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Sample/Assets audio, Speck emitters, QuickSlotButton.target,
//     BuffIndicator.refreshHero and the hero sprite calls.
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

class Char;

namespace hero {
namespace spells {

// Java: public class MnemonicPrayer extends TargetedClericSpell (:66).
class MnemonicPrayer : public TargetedClericSpell {
public:
	// Java: public static MnemonicPrayer INSTANCE = new MnemonicPrayer();
	// (:68).
	static MnemonicPrayer& INSTANCE;

	MnemonicPrayer() = default;
	~MnemonicPrayer() override = default;

	// Java (:70-73).
	int32_t icon() override;

	// Java (:75-78).
	int32_t targetingFlags() override;

	// Java (:80-83).
	bool canCast(Hero& hero) override;

	// Java (:193-195).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:85-123).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;

private:
	// Java (:125-191).
	void affectChar(Char& ch, float extension);
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
