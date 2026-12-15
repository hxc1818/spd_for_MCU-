// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineLargeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MineLargeRoom.java (194 lines)
//
// WHAT THIS IS: the LARGE room of the Blacksmith's mining branch. It is a
// CaveRoom (see MineEntrance.h's base-class note) with an 11x11 minimum, 55%
// patch fill, and quest-type-specific contents: a sealed crystal vault with a
// CrystalGuardian, a GnollSapper/GnollGuard pair with barricades and
// GnollRockfallTrap traps, or a dense high-grass garden with a FungalSentry.
//
// PORTED:
//   * sizeCatProbs {0,1,0}, minWidth/minHeight 11, fill() 0.55f,
//     mobSpawnWeight() 1 (a C++ SHADOW -- StandardRoom::mobSpawnWeight is
//     non-virtual; see MineGiantRoom.h's note);
//   * the Crystal branch's findInternalCells() flood and sealed-vault loop,
//     the vein scatter, and the Gnoll branch's door sealing/boulder field, in
//     Java's exact draw order;
//   * the Fungi branch's high-grass conversion and grass ellipses.
//
// GUARDED (unported dependencies; each refuses at exactly the Java line):
//   * CrystalGuardian / FungalSentry / GnollSapper / GnollGuard are resolved
//     through the runtime class registry; a missing entry refuses by name.
//   * GnollSapper::linkPartner and Level::setTrap have no C++ port at all, so
//     the Gnoll branch refuses after the mobs are constructed (with real
//     classes registered) at those calls.
//   * Blacksmith.Quest.Type() goes through the MineQuest seam.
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

class MineLargeRoom : public MineCaveRoom {
public:
	MineLargeRoom();
	~MineLargeRoom() override = default;

	// Java: @Override public float[] sizeCatProbs() (:45-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight() (:50-53) / minWidth() (:55-58)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public int mobSpawnWeight() (:65-70).
	// C++ SHADOW of the non-virtual StandardRoom::mobSpawnWeight.
	int mobSpawnWeight() const;

	// Java: @Override public void paint(Level level) (:72-215)
	void paint(Level& level) override;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected float fill() (:60-63)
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
