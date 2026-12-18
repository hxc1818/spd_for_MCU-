// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ScrollEmpower (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ScrollEmpower.java (94 lines): the "your next scrolls are free"
//   counter from the Scroll of Empowerment.
//     * reset(int) keeps the larger count (:38-41);
//     * use() consumes one and detaches at zero (:43-48);
//     * detach() refreshes the quickslot (:51-54);
//     * icon is BuffIndicator.WAND tinted like a scroll (:57-74), with the
//       count as icon text, a 3-turn fade and desc() (:77-79);
//     * "left" round-trips (:84-93).
//
// Item.updateQuickslot() is ported (it flags the GameScene item-display
// refresh, Wave 51), so the two refreshes are kept as calls, exactly like
// Java.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class ScrollEmpower : public Buff {
public:
	// Java's instance initializer (:32-36): POSITIVE.
	ScrollEmpower();

	// Java (:38-41) / (:43-48).
	void reset(int left);
	void use();

	// Java (:51-54).
	void detach() override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:84-93).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int left = 0; (:34).
	int32_t left = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
