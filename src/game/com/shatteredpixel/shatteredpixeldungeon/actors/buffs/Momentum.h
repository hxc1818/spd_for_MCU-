// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Momentum (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Momentum.java (247 lines): the Duelist's Momentum. A POSITIVE Buff
//   that acts just before the hero (HERO_PRIO + 1), builds up to 10 stacks
//   while moving (or from stealth with the Speedy Stealth talent), decays when
//   standing still, and can be spent on a free-running burst.
//
// PORTED: the stack/freerun/cooldown bookkeeping, gainStack(), act()'s decay
// and stealth gain, freerunning(), speedMultiplier(), evasionBonus(),
// doAction()'s state changes, the save triple and the Messages-backed
// name()/desc()/actionName().
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator is unported: setAction/clearAction/refresh, actionIcon
//     and secondaryVisual are skipped; indicatorColor() keeps its constant.
//   * Sample/emitter/SpellSprite in doAction() are audio/visual only.
//   * icon() uses BuffIndicator.MOMENTUM (51), which ui/BuffIndicator.h does
//     not carry yet (READ-ONLY in this wave); the port returns NONE.
//   * Dungeon.hero reads refuse loudly when the hero is null, exactly Java's
//     NPE (the Speedy Stealth and Evasive Armor talent lookups).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Momentum : public Buff {
public:
	// Java's instance initializer (:40-46): POSITIVE and acting before the
	// hero.
	Momentum();

	// Java (:49-53).
	void detach() override;
	// Java (:55-89).
	bool act() override;

	// Java: public void gainStack() (:91-100)
	void gainStack();
	// Java: public boolean freerunning() (:102-104)
	bool freerunning();
	// Java: public float speedMultiplier() (:106-115)
	float speedMultiplier();
	// Java: public int evasionBonus(int heroLvl, int excessArmorStr) (:117-125)
	int32_t evasionBonus(int32_t heroLvl, int32_t excessArmorStr);

	// Java (:127-170).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	// Java (:172-199).
	spd::String name() override;
	spd::String desc() override;

	// Java (:201-227).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:229-232) / (:257-259).
	spd::String actionName();
	int32_t indicatorColor();
	// Java (:261-273): the state changes are real, the audio/visual tail is
	// skipped.
	void doAction();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:38-44).
	int32_t momentumStacks = 0;
	int32_t freerunTurns = 0;
	int32_t freerunCooldown = 0;
	bool movedLastTurn = true;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
