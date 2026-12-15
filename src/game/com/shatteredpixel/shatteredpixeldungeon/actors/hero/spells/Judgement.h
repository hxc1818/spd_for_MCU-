// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Judgement (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Judgement.java (104 lines)
//
// PORTED:
//   * INSTANCE (:43), icon() (:45-48), chargeUse() = 3 (:50-53), canCast()'s
//     talent + Ascended-Form gate (:55-60);
//   * desc() (:94-103), including the Ascended-Form total when its buff is
//     absent (the only representable state in this build);
//   * onCast()'s hero.busy() (:90) and the real prelude of the attack
//     callback (:65-71): the damage base from the talent.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 59 with a comment.
//   * AscendedForm$AscendBuff is unported. Its class can be queried by name
//     (a Buff is a Bundlable), but its `spellCasts` field cannot be read, so
//     the callback refuses loudly after the damage base is computed -- the
//     same policy Flash.cpp uses for `flashCasts`.
//   * Hero.heroDamageIntRange is reproduced locally: the ThirteenLeafClover
//     branch is unported but its chance is 0 without the trinket, so the
//     Random.Float() draw is kept and the branch is unreachable.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GameScene.flash, Sample/Assets audio, hero.sprite.attack() and the
//     CharSprite burst;
//   * AscendedForm$AscendBuff.spellCasts (the damage bonus and the reset).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class Judgement extends ClericSpell (:41).
class Judgement : public ClericSpell {
public:
	// Java: public static Judgement INSTANCE = new Judgement(); (:43).
	static Judgement& INSTANCE;

	Judgement() = default;
	~Judgement() override = default;

	// Java (:45-48).
	int32_t icon() override;

	// Java (:50-53).
	float chargeUse(Hero& hero) override;

	// Java (:55-60).
	bool canCast(Hero& hero) override;

	// Java (:62-92).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:94-103).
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
