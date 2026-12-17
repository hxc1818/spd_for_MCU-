// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AllyBuff (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/AllyBuff.java (78 lines): the abstract base for buffs that convert
//   an enemy into an ally.
//
//   * revivePersists = true (instance initializer);
//   * attachTo() flips the target's alignment to ALLY and detaches an attached
//     PinCushion;
//   * affectAndLoot(Mob, Hero, Class) (:58-83): apply the ally buff through
//     the registry, and if it attached to a former enemy grant the death
//     rewards -- rollToDropLoot(), Statistics/Badges/Bestiary,
//     AscensionChallenge, Hero exp and MonkEnergy. Only the floating exp text
//     (a sprite effect) is skipped.
//
// ABSTRACTNESS: Java marks the class abstract although it has no abstract
// method. C++ has no such modifier, so the constructor is protected -- no
// direct instance can be created outside a subclass, which is the same
// compile-time contract.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace mobs {
class Mob;
}  // namespace mobs
namespace hero {
class Hero;
}  // namespace hero

namespace buffs {

class AllyBuff : public Buff {
public:
	// Java (:44-56): super, then the alignment flip and PinCushion detach.
	bool attachTo(Char& target) override;

	// Java (:58-83): apply the ally buff and grant the death rewards if it
	// attached to a former enemy. See the header comment.
	static void affectAndLoot(mobs::Mob& enemy, hero::Hero& hero,
	                          const char* buffCls);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java's `abstract class AllyBuff` contract: only subclasses construct.
	AllyBuff();
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
