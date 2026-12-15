// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Smite (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Smite.java (132 lines)
//
// PORTED:
//   * INSTANCE, icon() (:48-51), targetingFlags() = STOP_TARGET (:53-56),
//     desc() (:58-63), chargeUse() = 2 (:65-68), canCast()'s Paladin gate
//     (:70-73);
//   * onTargetSelected() (:75-118): the target validation, the tracker
//     attach/detach, the charm/FOV/canAttack re-check, the accuracy selection
//     and the real attack, then Invisibility.dispel(), the hero turn and
//     onSpellCast();
//   * bonusDmg() (:120-128), with Hero.heroDamageIntRange reproduced;
//   * the nested SmiteTracker (:130).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 54 with a comment.
//   * The attack callback of hero.sprite.attack() is VFX; its body runs
//     immediately, exactly like the neighbouring ports.
//   * Hero.heroDamageIntRange is reproduced locally: the ThirteenLeafClover
//     branch is unported but its chance is 0 without the trinket, so the
//     Random.Float() draw is kept and the branch is unreachable.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, AttackIndicator, Sample/Assets audio and the CharSprite
//     burst.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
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

// Java: public class Smite extends TargetedClericSpell (:44).
class Smite : public TargetedClericSpell {
public:
	// Java (:130): public static class SmiteTracker extends FlavourBuff {};
	class SmiteTracker;

	// Java: public static Smite INSTANCE = new Smite(); (:46).
	static Smite& INSTANCE;

	Smite() = default;
	~Smite() override = default;

	// Java (:48-51).
	int32_t icon() override;

	// Java (:53-56).
	int32_t targetingFlags() override;

	// Java (:58-63).
	spd::String desc() override;

	// Java (:65-68).
	float chargeUse(Hero& hero) override;

	// Java (:70-73).
	bool canCast(Hero& hero) override;

	// Java (:120-128).
	static int32_t bonusDmg(Hero& attacker, Char& defender);

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:75-118).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

// Java (:130): an empty marker buff.
class Smite::SmiteTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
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
