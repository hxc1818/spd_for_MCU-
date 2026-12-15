// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Hunger (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Hunger.java (219 lines): the satiety meter every hero carries.
//     * act() (:64-124) grows `level` by one point per turn (slowed by
//       Shadows, and SaltCube's trinket factor which is exactly 1 here),
//       damages the hero on the way into starvation, and parks the buff
//       (diactivate) once its target is dead or is not a Hero;
//     * satisfy()/affectHunger() (:128-167) lower the level, dump excess
//       energy into the partial starvation damage, and forward NEGATIVE
//       energy to WellFed instead of touching the meter;
//     * isStarving()/hunger() (:169-176) read the meter, and
//       icon()/name()/desc() (:178-210) are the HUD strings;
//     * storeInBundle/restoreFromBundle (:50-61) round-trip "level" and
//       "partialDamage".
//
// NOT PORTED (each named at its site in Hunger.cpp):
//   * Hero.Doom (:38 + onDeath :212-219) -- the interface does not exist in
//     the port, so onDeath() keeps its Java name and refuses loudly (the
//     Burning/ToxicGas rule).
//   * GLog's onhungry/onstarving messages, Badges.validateDeathFromHunger,
//     Dungeon.fail, BuffIndicator.refreshHero() and the Adventurer's Guide
//     popup -- all UI/meta layers this headless port does not have.
//
// The two static constants are part of the public contract: Food reads
// HUNGRY for its default energy and WellFed reads STARVING for its reset
// (both static constexpr, inline in C++17, exactly like Java's fields).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Hunger : public Buff {
public:
	// Java: public static final float HUNGRY = 300f; (:40) /
	// public static final float STARVING = 450f; (:41).
	static constexpr float HUNGRY = 300.0f;
	static constexpr float STARVING = 450.0f;

	// Java (:64-124).
	bool act() override;

	// Java (:128-130).
	void satisfy(float energy);
	// Java (:132-134).
	void affectHunger(float energy);
	// Java (:136-167) -- the real body.
	void affectHunger(float energy, bool overrideLimits);

	// Java (:169-171) / (:173-176).
	bool isStarving();
	int32_t hunger();

	// Java (:178-210).
	int32_t icon() override;
	spd::String name() override;
	spd::String desc() override;

	// Java: @Override public void onDeath() (:212-219) -- Hunger implements
	// Hero.Doom, which is unported; kept as a plain callback.
	void onDeath();

	// Java (:50-61).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float level; (:43) / private float partialDamage; (:44).
	float level = 0.0f;
	float partialDamage = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
