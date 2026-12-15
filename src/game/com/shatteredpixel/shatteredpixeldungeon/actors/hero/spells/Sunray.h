// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Sunray (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Sunray.java (139 lines)
//
// PORTED:
//   * INSTANCE, icon() (:51-54), desc() (:56-62), canCast()'s talent gate
//     (:64-67);
//   * onTargetSelected() (:69-134): the Ballistica aim and self-target guard,
//     the UNDEAD/DEMONIC flat damage versus the rolled damage, the
//     Blindness/Paralysis interaction with the two trackers, the Priest
//     Illuminated rider and the hero turn;
//   * the nested SunRayUsedTracker (:136) and SunRayRecentlyBlindedTracker
//     (:137).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 46 with a comment.
//   * Hero.heroDamageIntRange is reproduced locally: the ThirteenLeafClover
//     branch is unported but its chance is 0 without the trinket, so the
//     Random.Float() draw is kept and the branch is unreachable.
//   * ch.damage(..., Sunray.this) becomes a DamageSource carrying Sunray's
//     dotted class name: Char's token has no ClericSpell instance slot.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, QuickSlotButton.target, Sample/Assets audio, the SunRay beam
//     and the CharSprite burst.
#pragma once

#include <cstdint>
#include <optional>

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

// Java: public class Sunray extends TargetedClericSpell (:47).
class Sunray : public TargetedClericSpell {
public:
	// Java (:136): public static class SunRayUsedTracker extends Buff {}.
	class SunRayUsedTracker;
	// Java (:137): public static class SunRayRecentlyBlindedTracker extends
	// FlavourBuff {}.
	class SunRayRecentlyBlindedTracker;

	// Java: public static final Sunray INSTANCE = new Sunray(); (:49).
	static Sunray& INSTANCE;

	Sunray() = default;
	~Sunray() override = default;

	// Java (:51-54).
	int32_t icon() override;

	// Java (:56-62).
	spd::String desc() override;

	// Java (:64-67).
	bool canCast(Hero& hero) override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:69-134).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

// Java (:136): an empty marker buff.
class Sunray::SunRayUsedTracker : public buffs::Buff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:137): an empty marker flavour buff.
class Sunray::SunRayRecentlyBlindedTracker : public buffs::FlavourBuff {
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
