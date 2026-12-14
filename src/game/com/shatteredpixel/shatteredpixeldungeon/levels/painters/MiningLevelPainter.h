// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.MiningLevelPainter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/painters/
//   MiningLevelPainter.java (180 lines)
//
// WHAT THIS IS: the Caves painter for the Mining branch. It pads the level by
// 3 instead of 1-2, replaces the decorative gold pass with one that counts
// existing WALL_DECO/DarkGold and scatters exactly `goldToAdd` more on walls
// next to floor, tapers doors into walls (90% hidden, merged when empty), and
// removes every CHASM the Caves pass left behind.
//
// WHAT IS A LOUD STUB: counting DarkGold in heaps (:61-65) needs Heap/Item and
// the DarkGold subclass, which are unported. Empty heaps (the only kind this
// build can hold) count nothing and continue; a non-empty heap aborts naming
// the missing classes. `r instanceof MineSecretRoom` (:72) is an unported
// concrete room: the -fno-rtti isInstanceOf() chain answers false, exactly
// because no such object can exist here.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CavesPainter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

class MiningLevelPainter : public CavesPainter {
public:
	MiningLevelPainter() = default;
	~MiningLevelPainter() override = default;

	// Java: public RegularPainter setGold(int amount) (:48-51)
	RegularPainter& setGold(int amount);

protected:
	// Java: @Override protected int padding(Level level) (:41-44)
	int padding(Level& level) override;

	// Java: @Override protected void generateGold(Level level,
	//                                              ArrayList<Room> rooms)
	// (:53-118)
	void generateGold(Level& level, spd::ArrayList<Room*>& rooms) override;

	// Java: @Override protected void paintDoors(Level l,
	//                                           ArrayList<Room> rooms)
	// (:120-167)
	void paintDoors(Level& l, spd::ArrayList<Room*>& rooms) override;

	// Java: @Override protected void decorate(Level level,
	//                                         ArrayList<Room> rooms)
	// (:169-179)
	void decorate(Level& level, spd::ArrayList<Room*>& rooms) override;

private:
	int goldToAdd = 0;
};

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
