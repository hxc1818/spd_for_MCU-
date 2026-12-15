// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// UnstableSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   UnstableSpell.java (151 lines):
//
//   * the weighted scroll table (:45-59) and the non-combat/combat sets
//     (:61-87), as dotted Java names;
//   * onCast() (:89-114): the relevance reroll and the delegated read are
//     real. detach(), Catalog and the audio/UI tail are documented skips;
//   * value()/energyVal() (:116-124).
//
// TABLE ORDER: Java keys the weights by Class in a HashMap, and
// Random.chances() iterates keySet(). A C++ port cannot reproduce Java's
// HashMap bucket order; the table keeps the Java static-block insertion order
// and the same weights (compat Random.h documents this semantic-not-byte
// equivalence). A caller that wants Java's exact draw stream must not rely on
// this order.
//
// BUNDLE: UnstableSpell adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class UnstableSpell : public Spell {
public:
	UnstableSpell();
	~UnstableSpell() override = default;

	// Java (:89-114).
	void onCast(actors::hero::Hero& hero) override;

	// Java (:116-119) / (:121-124). Lower values, as it is cheaper to make.
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
