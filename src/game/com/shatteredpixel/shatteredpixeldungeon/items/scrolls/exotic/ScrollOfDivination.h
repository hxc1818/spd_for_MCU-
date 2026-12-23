// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfDivination (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfDivination.java (148 lines):
//
//   * doRead() (:49-122): the weighted draw loop that identifies up to four
//     unknown item TYPES -- potions and scrolls through identify(), rings
//     through setKnown() -- with Java's exact probability bookkeeping
//     (baseProbs {3,3,3}, a pick decrements its weight, an exhausted pool
//     zeroes it, the default branch restores the base weights), then
//     readAnimation() + identify().
//   * the instance initializer (:39-41) only sets the icon.
//
// TEST SEAM: the pools come from Potion.getUnknown()/Scroll.getUnknown()/
// Ring.getUnknown(), now ported. setUnknownPoolsForTest() can still install
// three literal lists (they must be sets of registered classes and outlive the
// call) to pin the draw loop; with no seam installed doRead() reads the real
// registry sets.
//
// NOT PORTED (no headless state): Identification/Sample (VFX/audio), the
// WndDivination window (it only displays the identified list) and
// readAnimation() (Scroll's loud stub, only with a real sprite).
//
// BUNDLE: ScrollOfDivination adds no save keys.
#pragma once

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfDivination : public ExoticScroll {
public:
	// The three unknown-class sets Java's doRead() starts from, as JVM binary
	// names (each list is a set: no duplicates).
	struct UnknownPools {
		spd::ArrayList<const char*> potions;
		spd::ArrayList<const char*> scrolls;
		spd::ArrayList<const char*> rings;
	};

	// Port-only test seam for the unported getUnknown() queries. `pools` is
	// borrowed and must outlive the next doRead(); pass nullptr to restore the
	// loud refusal.
	static void setUnknownPoolsForTest(const UnknownPools* pools);

	const char* javaClassName() const override;

	ScrollOfDivination();
	~ScrollOfDivination() override = default;

	// Java (:49-122).
	void doRead() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
