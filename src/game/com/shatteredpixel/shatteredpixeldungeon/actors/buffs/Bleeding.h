// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Bleeding (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Bleeding.java (150 lines): a NEGATIVE, announced DOT buff.
//     * set(level[, source]) pre-applies the first loss with
//       Random.NormalFloat(level/2, level) and keeps the strongest source;
//     * act() damages for round(level), then halves the level with another
//       NormalFloat draw; it detaches at round(level) <= 0 (:94-125);
//     * detach()/set()/act() invalidate Char's incoming-DOT cache;
//     * totalIncomingDMG() is round(level*4) -- the average total (:145-149).
//
// The `source` Class (Chasm/Sacrificial/Sickle) only feeds two death hooks:
// the hero-death Badges/GLog block refuses when the target is the hero, and
// the Sickle ability-kill branch refuses when source is the Sickle tracker.
// Both need unported classes.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Bleeding : public Buff, public Buff::DOTbuff {
public:
	Bleeding();

	// Java: public float level() (:50-52)
	float level() const;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	void set(float level);
	void set(float level, const spd::Class* source);
	void extend(float amount);

	int32_t icon() override;
	spd::String iconTextDisplay() override;

	bool act() override;
	void detach() override;

	spd::String desc() override;
	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected float level; (:41) / private Class source; (:44)
	float level_ = 0.0f;
	const spd::Class* source = nullptr;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
