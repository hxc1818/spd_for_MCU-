// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// BeaconOfReturning (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   BeaconOfReturning.java (302 lines):
//
//   * the pre-3.3.0 save fields (:57-60) and the instance initializer
//     (:45-50): talentChance = 1/OUT_QUANTITY;
//   * onCast() (:62-89): with no tracker and no legacy depth the beacon is
//     set; otherwise Java opens a WndOptions. The window is unported, so
//     onCast() refuses there and onOptionSelected() is the port-only seam for
//     the window's onSelect (0 = set, 1 = return);
//   * onThrow()/doDrop()'s return-depth reset (:94-112);
//   * setBeacon() (:114-141) and returnBeacon() (:143-227), including the
//     same-level Pushing case (the Pushing actor itself is a visual; the
//     position change and occupyCell are kept) and the inter-level branch,
//     which refuses at InterlevelScene (unported);
//   * desc() (:229-243), the save hooks (:255-275) and value()/energyVal()
//     (:277-287).
//
// NOT PORTED: ItemSprite.Glowing (Item has no glowing in this port), Notes,
// GLog, Sample, the sprite operate calls, Catalog, Badges and the nested
// Recipe (Recipe is unported).
//
// NESTED CLASS: BeaconTracker is declared inside BeaconOfReturning and defined
// after it, with its own registry entry under the '$' binary name.
//
// BUNDLE: "depth", "branch" and (only when returnDepth != -1) "pos" -- Java's
// exact keys, on both the spell and the tracker.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class BeaconOfReturning : public Spell {
public:
	// Java (:57-60). Public in Java.
	int32_t returnDepth = -1;
	int32_t returnBranch = 0;
	int32_t returnPos = 0;

	// Java's instance initializer (:45-50).
	BeaconOfReturning();
	~BeaconOfReturning() override = default;

	// Java (:62-89). LOUD REFUSAL when the WndOptions would open.
	void onCast(actors::hero::Hero& hero) override;

	// Port-only seam for WndOptions.onSelect (:80-87): index 0 sets the
	// beacon, 1 returns to it, anything else does nothing (Java's switch).
	void onOptionSelected(int32_t index, actors::hero::Hero& hero);

	// Java (:94-103).
	void onThrow(int32_t cell) override;

	// Java (:105-112).
	void doDrop(actors::hero::Hero* hero) override;

	// Java (:229-243).
	spd::String desc() override;

	// Java (:255-275).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:277-281) / (:283-287).
	int value() override;
	int energyVal() override;

	// Java (:289-302): public static class BeaconTracker extends Buff.
	class BeaconTracker;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:114-141).
	void setBeacon(actors::hero::Hero& hero);
	// Java (:143-227).
	void returnBeacon(actors::hero::Hero& hero);
};

// Java (:289-302). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined.
class BeaconOfReturning::BeaconTracker : public actors::buffs::Buff {
public:
	// Java's instance initializer (:291-293): revivePersists = true.
	BeaconTracker();

	// Java (:295-298).
	int32_t returnDepth = -1;
	int32_t returnBranch = 0;
	int32_t returnPos = 0;

	// Java (:300-320).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
