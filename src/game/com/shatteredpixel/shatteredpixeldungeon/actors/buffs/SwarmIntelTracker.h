// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SwarmIntelTracker (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/SwarmIntelTracker.java (114 lines): the SWARM_INTELLIGENCE
//   challenge's sight tracker. Each act walks Dungeon.level.mobs, takes the
//   largest swarmAlertRange() of the mobs inside the target's field of view,
//   and schedules itself right after the next mob (or after at most 1 turn).
//   Saved under "alert_range"/"left".
//
// FAITHFUL JAVA QUIRK: restoreFromBundle reads the float leftAtZero with
// getInt (:111), truncating it -- kept, because a save written by Java has the
// truncated value too and the icon only tests `<= 0`.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class SwarmIntelTracker : public Buff {
public:
	// Java: public static final String ALERT_RANGE = "alert_range";
	// LEFT = "left"; (:96-97).
	static constexpr const char* ALERT_RANGE = "alert_range";
	static constexpr const char* LEFT = "left";

	bool act() override;

	int32_t icon() override;
	float iconFadePercent() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int alertRange = 0; (:33)
	//       private float leftAtZero; (:34)
	int32_t alertRange = 0;
	float leftAtZero = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
