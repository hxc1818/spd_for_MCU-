// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. LifeLinkSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/LifeLinkSpell.java (121 lines)
//
// PORTED:
//   * INSTANCE, icon() (:46-49), desc() (:51-54), canCast()'s talent and
//     ally gate (:56-61), chargeUse() = 2 (:63-66);
//   * onCast() (:68-102): the duration formula, the powered-ally branch, the
//     Stasis fallback, both LifeLink prolongations with their `object` ids,
//     the LifeLinkSpellBuff, the Stasis clear-time pair and the hero turn;
//   * the nested LifeLinkSpellBuff (:104-120): POSITIVE, HOLY_ARMOR icon and
//     the talent-scaled fade.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 65 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name.
//   * Stasis is ported in this batch; getStasisAlly() returns Char* (Java's
//     nullable Char, nullptr for null).
//   * Beam.HealthRay and the sprite calls are VFX; Sample audio is skipped.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Beam/Speck VFX, Sample/Assets audio and hero.sprite calls.
#pragma once

#include <cstdint>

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

// Java: public class LifeLinkSpell extends ClericSpell (:42).
class LifeLinkSpell : public ClericSpell {
public:
	// Java (:104-120): public static class LifeLinkSpellBuff extends
	// FlavourBuff.
	class LifeLinkSpellBuff;

	// Java: public static LifeLinkSpell INSTANCE = new LifeLinkSpell();
	// (:44).
	static LifeLinkSpell& INSTANCE;

	LifeLinkSpell() = default;
	~LifeLinkSpell() override = default;

	// Java (:46-49).
	int32_t icon() override;

	// Java (:51-54).
	spd::String desc() override;

	// Java (:56-61).
	bool canCast(Hero& hero) override;

	// Java (:63-66).
	float chargeUse(Hero& hero) override;

	// Java (:68-102).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	const messages::MessageClass* messageClass() const override;
};

// Java (:104-120).
class LifeLinkSpell::LifeLinkSpellBuff : public buffs::FlavourBuff {
public:
	// Java's instance initializer (:106-108): POSITIVE.
	LifeLinkSpellBuff();

	// Java (:110-113): BuffIndicator.HOLY_ARMOR.
	int32_t icon() override;

	// Java (:115-119).
	float iconFadePercent() override;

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
