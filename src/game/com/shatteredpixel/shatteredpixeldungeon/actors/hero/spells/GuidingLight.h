// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. GuidingLight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/GuidingLight.java (181 lines)
//
// PORTED:
//   * INSTANCE, icon() (:53-56) and the targeting flow's real logic
//     (:59-108): the Ballistica aim, the self-target guard, the bolt's damage
//     (with Hero.heroDamageIntRange's RNG draw), Illuminated +
//     WasIlluminatedTracker when the target survives, pressCell otherwise,
//     the hero's turn, onSpellCast() and the Priest cooldown;
//   * chargeUse() (:110-118) and desc() (:120-126);
//   * the three nested types: GuidingLightPriestCooldown (:128-147),
//     Illuminated (:149-178) and WasIlluminatedTracker (:180).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 40 with a comment.
//   * The MagicMissile callback is VFX; its body runs immediately after the
//     skipped animation, exactly like TargetedSpell::fx's callback.
//   * Hero.heroDamageIntRange is reproduced locally: the ThirteenLeafClover
//     branch is unported but its chance is 0 without the trinket, so the
//     Random.Float() draw is kept and the branch is unreachable.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, QuickSlotButton, Sample/Assets audio, MagicMissile/beam
//     VFX, hero.sprite calls, CharSprite burst and ActionIndicator.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class GuidingLight extends TargetedClericSpell (:49).
class GuidingLight : public TargetedClericSpell {
public:
	// Java (:128-147): public static class GuidingLightPriestCooldown extends
	// FlavourBuff.
	class GuidingLightPriestCooldown;
	// Java (:149-178): public static class Illuminated extends Buff.
	class Illuminated;
	// Java (:180): public static class WasIlluminatedTracker extends Buff.
	class WasIlluminatedTracker;

	// Java: public static final GuidingLight INSTANCE (:51).
	static GuidingLight& INSTANCE;

	GuidingLight() = default;
	~GuidingLight() override = default;

	// Java (:53-56).
	int32_t icon() override;

	// Java (:110-118).
	float chargeUse(Hero& hero) override;

	// Java (:120-126).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:59-108).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

// Java (:128-147).
class GuidingLight::GuidingLightPriestCooldown : public buffs::FlavourBuff {
public:
	// Java (:130-133): BuffIndicator.ILLUMINATED.
	int32_t icon() override;

	// Java (:135-138): icon.brightness(0.5f).
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:140).
	float iconFadePercent() override;

	// Java (:142-146).
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:149-178).
class GuidingLight::Illuminated : public buffs::Buff {
public:
	// Java's instance initializer (:151-153): NEGATIVE.
	Illuminated();

	// Java (:155-158): BuffIndicator.ILLUMINATED.
	int32_t icon() override;

	// Java (:166-177).
	spd::String desc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:180): an empty marker buff.
class GuidingLight::WasIlluminatedTracker : public buffs::Buff {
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
