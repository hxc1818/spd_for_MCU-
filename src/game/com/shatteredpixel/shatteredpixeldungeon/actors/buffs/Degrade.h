// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Degrade (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Degrade.java (80 lines): a NEGATIVE, announced FlavourBuff with a
//   30-turn DURATION, BuffIndicator.DEGRADE and the remaining-time fade. The
//   Warlock's Dark Bolt applies it to the hero.
//
// PORTED IN FULL: the instance initializer (:34-37), attachTo/detach
// (:39-54, including the hero HT refresh), reduceLevel (:56-68), icon
// (:70-73) and iconFadePercent (:75-78).
//
// SEAMS (unported dependencies, documented at each site in the .cpp):
//   * Item.updateQuickslot() -- the ported body is a documented no-op (the
//     quickslot UI is not ported), so the call keeps Java's shape.
//   * Hero.updateHT(false) -- ported for the headless hero; it refuses only
//     when the hero carries gear/buffs whose bonus is unported (Hero.cpp).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Degrade : public FlavourBuff {
public:
	// Java: public static final float DURATION = 30f; (:32).
	static constexpr float DURATION = 30.0f;

	// Java's instance initializer (:34-37): NEGATIVE + announced.
	Degrade();

	// Java: @Override public boolean attachTo(Char target) (:39-47).
	bool attachTo(Char& target) override;

	// Java: @Override public void detach() (:49-54).
	void detach() override;

	// Java: public static int reduceLevel( int level ) (:56-68) -- called by
	// Item.buffedLevel(): levels 1/2/3/4/5/6/... become 1/2/3/3/4/4/...
	static int32_t reduceLevel(int32_t level);

	int32_t icon() override;
	float iconFadePercent() override;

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
