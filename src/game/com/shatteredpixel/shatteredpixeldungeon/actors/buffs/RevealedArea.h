// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// RevealedArea (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/RevealedArea.java (86 lines): the Huntress Seer Shot reveal zone.
//   A POSITIVE FlavourBuff that remembers the revealed cell (pos) and the
//   depth/branch it belongs to; the three fields are saved with Java's exact
//   keys ("branch", "depth", "pos", declared order).
//
// SEAMS (documented at each site in the .cpp):
//   * detach()'s GameScene.updateFog(pos, 2) -- the scene fog layer is not
//     part of the headless port (GameScene has updateMap(), not updateFog()).
//     The buff still detaches normally.
//   * icon() uses BuffIndicator.MIND_VISION, which the port has.
//   * iconFadePercent() reads Dungeon.hero.pointsInTalent(SEER_SHOT); a null
//     hero is Java's NPE and refuses loudly.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class RevealedArea : public FlavourBuff {
public:
	// Java's instance initializer (:38-40): POSITIVE only.
	RevealedArea();

	// Java: public int pos, depth, branch; (:42)
	int32_t pos = 0;
	int32_t depth = 0;
	int32_t branch = 0;

	// Java: @Override public void detach() (:44-48).
	void detach() override;

	// Java (:50-53).
	int32_t icon() override;
	// Java (:55-58).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:60-64).
	float iconFadePercent() override;
	// Java (:66-69).
	spd::String desc() override;

	// Java (:71-86).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
