// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BeamingRay (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/BeamingRay.java (222 lines)
//
// PORTED:
//   * INSTANCE, icon() (:55-58), desc() (:60-63), targetingFlags() =
//     STOP_TARGET (:65-68), canCast() (:70-75);
//   * onTargetSelected() (:77-184): the ally/teleport-cell search with the
//     neighbour scan and true-distance tie-break, the range check (halved for
//     IMMOVABLE allies), the enemy target choice (Priest Illuminated), the
//     teleport, the aggro/boost bookkeeping and the hero's turn;
//   * the nested BeamingRayBoost (:186-220): POSITIVE, object field and save
//     key, DURATION = 10f, icon and fade.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 64 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name. Stasis is unported and
//     its stasisAlly field cannot be read, so getStasisAlly() refuses when the
//     StasisBuff is present and returns null otherwise, exactly like Java's
//     null checks.
//   * `ally instanceof DirectableAlly` is false in this build (the class is
//     unported and cannot exist); `ally instanceof Mob` is the port's
//     asHero() == null convention.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, QuickSlotButton, Beam/Sample VFX/audio, hero.sprite calls,
//     GameScene.add()/updateFog() and Stasis$StasisBuff.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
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

// Java: public class BeamingRay extends TargetedClericSpell (:51).
class BeamingRay : public TargetedClericSpell {
public:
	// Java (:186-220): public static class BeamingRayBoost extends
	// FlavourBuff.
	class BeamingRayBoost : public buffs::FlavourBuff {
	public:
		// Java's instance initializer (:188-190): POSITIVE.
		BeamingRayBoost();

		// Java: public int object = 0; (:192) -- the id of the char the boost
		// points at.
		int32_t object = 0;

		// Java: public static final float DURATION = 10f; (:194).
		static constexpr float DURATION = 10.0f;

		// Java (:198-208): the "object" key.
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		// Java (:210-213): BuffIndicator.HOLY_WEAPON.
		int32_t icon() override;

		// Java (:215-218).
		float iconFadePercent() override;

		// The Buff.h seam for Java's public `object` field.
		int32_t buffObject() const override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static BeamingRay INSTANCE = new BeamingRay(); (:53).
	static BeamingRay& INSTANCE;

	BeamingRay() = default;
	~BeamingRay() override = default;

	// Java (:55-58).
	int32_t icon() override;

	// Java (:60-63).
	spd::String desc() override;

	// Java (:65-68).
	int32_t targetingFlags() override;

	// Java (:70-75).
	bool canCast(Hero& hero) override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:77-184).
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
