// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// TrapMechanism (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/TrapMechanism.java (134 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:39-43) = 6 + 2*level;
//   * statsDesc() (:45-52);
//   * overrideNormalLevelChance(int) (:58-64), revealHiddenTrapChance(int)
//     (:70-76) and their no-arg forms (:54-56, :66-68);
//   * getNextFeeling() (:83-104): the per-run traps/chasm deck, seeded by
//     Dungeon.seed+1 through Random.pushGenerator(), shuffled once more per
//     call, and popped afterwards. Java's ArrayList<Boolean> is
//     std::vector<bool>; Random::shuffle is Collections.shuffle(list, peek()).
//   * the Bundle pair (:106-132) with Java's exact "feels"/"shuffles" keys.
//
// Dungeon.hero is required (Java NPEs on hero.belongings); the port refuses
// loudly in that case instead of dereferencing null.
//
// -fno-rtti: the Messages chain is TrapMechanism -> Trinket -> Item ->
// java.lang.Object.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class TrapMechanism : public Trinket {
public:
	TrapMechanism();
	~TrapMechanism() override = default;

	// Java (:45-52).
	spd::String statsDesc() override;

	// Java (:54-56).
	static float overrideNormalLevelChance();
	// Java (:58-64).
	static float overrideNormalLevelChance(int32_t level);

	// Java (:66-68).
	static float revealHiddenTrapChance();
	// Java (:70-76).
	static float revealHiddenTrapChance(int32_t level);

	// Java (:83-104). The next traps/chasm feeling, or NONE when the hero
	// does not carry this trinket.
	static levels::Level::Feeling getNextFeeling();

	// Java (:109-132).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:39-43).
	int32_t upgradeEnergyCost() override;

private:
	// Java (:78-81): true for traps, false for chasm.
	std::vector<bool> levelFeels;
	int32_t shuffles = 0;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
