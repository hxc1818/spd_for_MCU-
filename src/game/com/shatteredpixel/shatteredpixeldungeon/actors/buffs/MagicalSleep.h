// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicalSleep (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MagicalSleep.java (105 lines): the sleep a scroll/potion puts on a
//   char.
//     * attachTo(): only when not immune to Sleep; counts Char.paralysed up,
//       a full-HP ally is immediately released again, and a Mob is put into
//       its SLEEPING state (:36-60);
//     * act(): a Mob that left SLEEPING wakes the buff, an ally heals 1 HP
//       per turn (a Hero also rests) until full, then the buff detaches
//       (:62-78);
//     * detach(): releases the paralysis count and clears a Hero's resting
//       flag / an allied Mob's SLEEPING state (:80-91);
//     * icon() is BuffIndicator.MAGIC_SLEEP (:93-96); fx(false) clears the
//       visual paralysis only while it is the last source (:98-104).
//
// PORT NOTES (each site in MagicalSleep.cpp names its Java lines):
//   * `target instanceof Mob` uses the tree's asHero() seam (Hero and Mob are
//     the only direct Char subclasses); `target instanceof Hero` is
//     asHero() != nullptr. A target must therefore really be a Mob or a Hero
//     when it is cast -- the tests use a Mob subclass and the real Hero.
//   * GLog.i/p lines are message-only and GLog is unported, so they are
//     skipped (the MissileWeapon precedent).
//   * fx()'s CharSprite.State.PARALYSED is unported: with the headless null
//     sprite nothing happens; a real sprite refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class MagicalSleep : public Buff {
public:
	// Java (:36-60).
	bool attachTo(Char& target) override;

	// Java (:62-78).
	bool act() override;

	// Java (:80-91).
	void detach() override;

	int32_t icon() override;
	void fx(bool on) override;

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
