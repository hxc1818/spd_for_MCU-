// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. ShieldOfLight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/ShieldOfLight.java (146 lines)
//
// PORTED:
//   * INSTANCE, icon() (:49-52), targetingFlags() = STOP_TARGET (:54-57),
//     canCast()'s talent gate (:59-62), desc() (:103-108);
//   * onTargetSelected() (:64-101): the target/FOV/ally validation, the 4-turn
//     tracker on the hero with the target's id, the Priest Illuminated rider,
//     and the 3-turn duplicate on a Life-Linked powered ally;
//   * the nested ShieldOfLightTracker (:110-144): POSITIVE, LIGHT_SHIELD icon,
//     DURATION = 5f, the fade and the "object" save key.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 44 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name.
//   * ShieldOfLightTracker.object is a public int field like Java's; the
//     buffObject() seam exposes it to the -fno-rtti users as well.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, QuickSlotButton, Sample/Assets audio, Speck emitters and the
//     hero sprite calls.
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

// Java: public class ShieldOfLight extends TargetedClericSpell (:45).
class ShieldOfLight : public TargetedClericSpell {
public:
	// Java (:110-144): public static class ShieldOfLightTracker extends
	// FlavourBuff.
	class ShieldOfLightTracker;

	// Java: public static ShieldOfLight INSTANCE = new ShieldOfLight();
	// (:47).
	static ShieldOfLight& INSTANCE;

	ShieldOfLight() = default;
	~ShieldOfLight() override = default;

	// Java (:49-52).
	int32_t icon() override;

	// Java (:54-57).
	int32_t targetingFlags() override;

	// Java (:59-62).
	bool canCast(Hero& hero) override;

	// Java (:103-108).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:64-101).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;
};

// Java (:110-144).
class ShieldOfLight::ShieldOfLightTracker : public buffs::FlavourBuff {
public:
	// Java: public int object = 0; (:112) -- the id of the shielded char.
	int32_t object = 0;

	// Java: private static final float DURATION = 5; (:114).
	static constexpr float DURATION = 5.0f;

	// Java's instance initializer (:116-118): POSITIVE.
	ShieldOfLightTracker();

	// Java (:120-123): BuffIndicator.LIGHT_SHIELD.
	int32_t icon() override;

	// Java (:125-128).
	float iconFadePercent() override;

	// Java (:130-142).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// The Buff.h seam for Java's public `object` field.
	int32_t buffObject() const override;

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
