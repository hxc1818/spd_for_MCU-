// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Amok (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Amok.java (59 lines): a NEGATIVE, announced FlavourBuff drawn with
//   BuffIndicator.AMOK. Its only behaviour is detach() (:41-58): when the
//   target is an ENEMY, every ENEMY mob targeting it is calmed, and (if the
//   target is itself a Mob) the target calms every mob it targets, before the
//   normal FlavourBuff detach.
//
// `target instanceof Mob` uses the tree's -fno-rtti seam (Dread.cpp): Hero
// and Mob are the only direct Char subclasses, so a non-Hero Char is a Mob
// (Char::asHero() == nullptr).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Amok : public FlavourBuff {
public:
	// Java's instance initializer (:31-34): NEGATIVE + announced.
	Amok();

	// Java (:41-58).
	void detach() override;

	// Java (:36-39).
	int32_t icon() override;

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
