// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// ReclaimTrap (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   ReclaimTrap.java (159 lines):
//
//   * the instance initializer (:45-51): talentChance = 1/OUT_QUANTITY;
//   * affectTarget() (:54-92): with no stored trap, a visible active trap on
//     the target cell is disarmed and stored in the ReclaimedTrap buff; with
//     one stored, it is re-instantiated, placed and activated. Both halves are
//     Java's; the message-log and Bestiary calls are documented skips.
//   * desc() (:95-101) and value()/energyVal() (:122-130).
//
// NOT PORTED: ItemSprite.Glowing (Item has no glowing in this port), Sample
// audio, GLog, Bestiary and the nested Recipe (Recipe is unported).
//
// NESTED CLASS: ReclaimedTrap is declared inside ReclaimTrap and defined after
// it, with its own registry entry under the '$' binary name. Java's private
// `trap` field is public here (C++ nested classes are not implicitly
// accessible to their enclosing class).
//
// BUNDLE: ReclaimedTrap stores the trap Class under "trap" through
// Bundle::putClass (Java's "class <name>" spelling).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class ReclaimTrap : public TargetedSpell {
public:
	// Java's instance initializer (:45-51).
	ReclaimTrap();
	~ReclaimTrap() override = default;

	// Java (:54-92).
	void affectTarget(mechanics::Ballistica& bolt,
	                  actors::hero::Hero& hero) override;

	// Java (:95-101).
	spd::String desc() override;

	// Java (:122-126) / (:128-130).
	int value() override;
	int energyVal() override;

	// Java (:132-157): public static class ReclaimedTrap extends Buff.
	class ReclaimedTrap;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:132-157). Out of line, see the header note.
class ReclaimTrap::ReclaimedTrap : public actors::buffs::Buff {
public:
	// Java's instance initializer (:134-136): revivePersists = true.
	ReclaimedTrap();

	// Java: private Class<? extends Trap> trap; (:138). Public here because
	// C++ nested classes have no implicit access to the enclosing class.
	const spd::Class* trap = nullptr;

	// Java (:140-148).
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
