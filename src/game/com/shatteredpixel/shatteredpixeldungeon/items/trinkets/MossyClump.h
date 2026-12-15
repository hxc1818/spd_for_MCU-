// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// MossyClump (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/MossyClump.java (121 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:39-43) = 10 + 5*level (the larger-cost trinket);
//   * statsDesc() (:45-52);
//   * overrideNormalLevelChance(int) (:58-64) and the no-arg form (:54-56);
//   * getNextFeeling() (:71-92): the per-run grass/water deck, seeded by
//     Dungeon.seed+1 through Random.pushGenerator(), shuffled once more per
//     call, and popped afterwards. Java's ArrayList<Boolean> is
//     std::vector<bool>; Random::shuffle is the same
//     Collections.shuffle(list, peek()) body.
//   * the Bundle pair (:97-120) with Java's exact "feels"/"shuffles" keys.
//
// Dungeon.hero is required (Java NPEs on hero.belongings); the port refuses
// loudly in that case instead of dereferencing null.
//
// -fno-rtti: the Messages chain is MossyClump -> Trinket -> Item ->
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

class MossyClump : public Trinket {
public:
	MossyClump();
	~MossyClump() override = default;

	// Java (:45-52).
	spd::String statsDesc() override;

	// Java (:54-56).
	static float overrideNormalLevelChance();
	// Java (:58-64).
	static float overrideNormalLevelChance(int32_t level);

	// Java (:71-92). The next grass/water feeling, or NONE when the hero
	// does not carry this trinket.
	static levels::Level::Feeling getNextFeeling();

	// Java (:97-120).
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
	// Java (:66-69): true for grass, false for water. The deck ensures a
	// little consistency of the RNG.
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
