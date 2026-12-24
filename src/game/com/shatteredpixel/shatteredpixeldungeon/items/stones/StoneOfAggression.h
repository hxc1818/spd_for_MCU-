// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfAggression (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfAggression.java (99 lines)
//
// WHAT THIS IS: the runestone that makes the non-boss char on the thrown cell
// aggressive for 20 turns, plus the nested Aggression FlavourBuff.
//
// PORTED:
//   * activate() (:44-57): Actor.findChar, the BOSS/MINIBOSS property gate and
//     Buff.prolong(ch, Aggression.class, DURATION);
//   * Aggression (:59-97): DURATION = 20f, NEGATIVE + announced, icon()
//     TARGETED, iconFadePercent() and detach() (which resets enemy-to-enemy
//     aggro involving the target before the base detach).
//
// NOT PORTED: the instance initializer's image (:39-41), the CellEmitter
// SCREAM particles and Sample audio (:54-55) -- asset id / VFX / audio.
//
// `target instanceof Mob` inside Aggression.detach() uses Char::asHero() ==
// nullptr, the port's hierarchy seam (see the .cpp).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfAggression : public Runestone {
public:
	StoneOfAggression();
	~StoneOfAggression() override = default;

	// Java (:44-57).
	void activate(int32_t cell) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:59-97): public static class Aggression extends FlavourBuff.
	class Aggression;
};

// Defined after the enclosing class: a nested class cannot derive from its
// still-incomplete enclosing class (defined out of line like
// WandOfLightning::LightningCharge).
class StoneOfAggression::Aggression : public actors::buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:61)
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:63-66): NEGATIVE + announced.
	Aggression();
	~Aggression() override = default;

	// Java (:68-71).
	int32_t icon() override;

	// Java (:73-76).
	float iconFadePercent() override;

	// Java (:78-95).
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
