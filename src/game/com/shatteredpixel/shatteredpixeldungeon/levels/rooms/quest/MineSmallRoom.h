// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSmallRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MineSmallRoom.java (92 lines)
//
// WHAT THIS IS: the NORMAL room of the Blacksmith's mining branch. It is a
// CaveRoom (see MineEntrance.h's base-class note) with a 6x6 minimum, 40%
// patch fill, and quest-type-specific decoration: crystal veins, a sealed
// boulder field with some EMPTY_DECO, or nothing beyond the cave base.
//
// PORTED: sizeCatProbs {1,0,0}, minWidth/minHeight max(6, super), fill 0.40f,
// and the whole paint() body -- this room constructs no mobs.
//
// GUARDED: Blacksmith.Quest.Type() goes through the MineQuest seam
// (MineEntrance.h); without a provider paint refuses before the branches.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineEntrance.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class MineSmallRoom : public MineCaveRoom {
public:
	MineSmallRoom();
	~MineSmallRoom() override = default;

	// Java: @Override public int minWidth() (:39-42) / minHeight() (:44-47)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:45-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:55-107)
	void paint(Level& level) override;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected float fill() (:50-53)
	float fill() const override;
};

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
