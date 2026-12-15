// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// WellFed (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/WellFed.java (115 lines): the "well fed" bonus from eating.
//     * act() (:44-64) counts `left` down, heals 1 HP every 18 turns while
//       below max, clears a Hero's resting flag at full HP or expiry, and
//       detaches at -1;
//     * reset() (:66-74) refills to Hunger.STARVING (a third of that under
//       the NO_FOOD challenge) and extend() adds more turns;
//     * icon/iconFadePercent/iconTextDisplay/desc (:81-99) are the HUD;
//     * "left" round-trips (:105-114).
//
// NOT PORTED: the FloatingText heal popup and CharSprite.POSITIVE status
// (:54), which need the sprites batch. SaltCube's trinket multiplier is
// exactly 1 here (no trinket can exist), so the TICK spend is Java's.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class WellFed : public Buff {
public:
	// Java's instance initializer (:36-39): POSITIVE + announced.
	WellFed();

	// Java (:44-64).
	bool act() override;

	// Java (:66-74) / (:76-78).
	void reset();
	void extend(float duration);

	// Java (:81-99).
	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:105-114).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: int left; (:41) -- package-private, and Hunger (the same Java
	// package) both reads and mutates it in Hunger.affectHunger (:138-142).
	// The port keeps it public so the cross-buff access stays possible; the
	// exact Java name is the point (a save key and two buffs depend on it).
	// (The save key LEFT is private in Java, so it stays file-local in
	// WellFed.cpp.)
	int32_t left = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
