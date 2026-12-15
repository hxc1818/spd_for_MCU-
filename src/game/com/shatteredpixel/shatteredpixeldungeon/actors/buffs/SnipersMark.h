// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SnipersMark (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/SnipersMark.java (140 lines): the Huntress Sniper's Mark. A
//   POSITIVE FlavourBuff lasting DURATION = 4 turns that remembers the marked
//   char id (`object`, exposed through Buff::buffObject like Java's public
//   field) and the bonus damage the next SpiritBow shot gets.
//
// PORTED:
//   * set(object, bonus), the save pair ("object"/"bonus"), iconFadePercent();
//   * actionName() -- the SpiritBow augment switch, with Java's null bow
//     spelling (C++ has no null String, so the EMPTY String is Java's null,
//     the same convention Buff::heroMessage documents);
//   * indicatorColor() (a plain constant, no UI needed).
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator is not ported: set()'s setAction(this), detach()'s
//     clearAction(this), actionIcon()/primaryVisual()/doAction() are the
//     action-bar UI. actionName()/indicatorColor() keep their pure logic.
//   * icon() uses BuffIndicator.MARK (27), which ui/BuffIndicator.h does not
//     carry yet (it is READ-ONLY in this wave); the port returns NONE and
//     documents the id.
//   * doAction()'s QuickSlotButton.autoAim and SpiritArrow.cast() are
//     unported; the method is not declared rather than half-ported.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class SnipersMark : public FlavourBuff {
public:
	// Java: public static final float DURATION = 4f; (:43)
	static constexpr float DURATION = 4.0f;

	// Java's instance initializer (:45-47): POSITIVE only.
	SnipersMark();

	// Java: public int object = 0; (:38) / public float percentDmgBonus = 0;
	// (:39). The field keeps Java's spelling; the Buff.h seam exposes it.
	int32_t object = 0;
	float percentDmgBonus = 0.0f;

	// Java (:49-57). The parameter is renamed objectId: C++ cannot carry
	// Java's parameter/field shadowing (the same rule as Buff::attachTo).
	void set(int32_t objectId, float bonus);

	// Java (:59-63).
	void detach() override;

	// Java (:65-77).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:79-82) -- BuffIndicator.MARK is not ported, see the header note.
	int32_t icon() override;
	// Java (:84-87).
	float iconFadePercent() override;

	// Java (:89-100). The Action interface itself is unported; these keep the
	// pure-logic members.
	spd::String actionName();
	// Java (:108-110).
	int32_t indicatorColor();

	// The Buff.h -fno-rtti seam for Java's public `object` field (:38).
	int32_t buffObject() const override;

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
