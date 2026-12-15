// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. AuraOfProtection (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/AuraOfProtection.java (113 lines)
//
// PORTED:
//   * the INSTANCE singleton, icon() (:42-45), desc() (:47-52),
//     chargeUse() = 2 (:54-57), canCast()'s talent gate (:59-62) and onCast()
//     (:64-77): AuraBuff for DURATION, the hero's spend/busy and onSpellCast();
//   * the nested AuraBuff (:79-111): POSITIVE, DURATION = 20f, the
//     remaining-time fade and its identity seams.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only, so icon() returns the Java id 56 with a comment.
//   * DURATION stays a mutable static float like Java's (inline static).
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * AuraBuff.fx(boolean) (:94-104) is Emitter/Speck VFX only, omitted like
//     every other particle effect; the headless sprite is null anyway.
//   * Sample/Assets audio and hero.sprite.operate() are skipped.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class AuraOfProtection extends ClericSpell (:38).
class AuraOfProtection : public ClericSpell {
public:
	// Java (:79-111): public static class AuraBuff extends FlavourBuff.
	class AuraBuff : public buffs::FlavourBuff {
	public:
		// Java: public static float DURATION = 20f; (:81).
		inline static float DURATION = 20.0f;

		// Java's instance initializer (:85-87): POSITIVE.
		AuraBuff();

		// Java (:89-92): BuffIndicator.PROT_AURA.
		int32_t icon() override;

		// Java (:106-109).
		float iconFadePercent() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static AuraOfProtection INSTANCE = new AuraOfProtection();
	// (:40). A process-lifetime singleton, see ClericSpell.h.
	static AuraOfProtection& INSTANCE;

	AuraOfProtection() = default;
	~AuraOfProtection() override = default;

	// Java (:42-45).
	int32_t icon() override;

	// Java (:47-52).
	spd::String desc() override;

	// Java (:54-57).
	float chargeUse(Hero& hero) override;

	// Java (:59-62).
	bool canCast(Hero& hero) override;

	// Java (:64-77).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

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
