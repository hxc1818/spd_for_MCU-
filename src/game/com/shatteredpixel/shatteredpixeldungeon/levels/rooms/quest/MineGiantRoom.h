// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineGiantRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MineGiantRoom.java (125 lines)
//
// WHAT THIS IS: the GIANT room of the Blacksmith's mining branch. It is a
// CaveRoom (see MineEntrance.h's base-class note) with a 70% patch fill and a
// quest-type-specific centrepiece: crystal veins + CrystalSpire, a boulder
// arena around a GnollGeomancer with RockArmor, a layered grass garden with a
// FungalCore, or a plain empty ellipse.
//
// PORTED:
//   * sizeCatProbs {0,0,1} (GIANT), fill() 0.70f, mobSpawnWeight() 1;
//   * paint()'s four branches and their exact draw order, up to the point a
//     branch constructs an unported mob.
//
// NAME/OVERRIDE DEVIATION: Java overrides StandardRoom.mobSpawnWeight(), but
// the C++ StandardRoom declares it non-virtual (frozen header). This override
// is therefore a C++ SHADOW: called through MineGiantRoom it returns 1, called
// through StandardRoom*/Room* it does not -- the same documented divergence
// RotHeart.h records for beckon()/getCloser().
//
// GUARDED:
//   * CrystalSpire, FungalCore and GnollGeomancer are not ported at this
//     commit (Wave 32A owns the Blacksmith family). They are resolved through
//     the runtime class registry; with no registration the paint refuses
//     loudly by Java name. GnollGeomancer.RockArmor is a nested class of an
//     unported class and is named in that refusal.
//   * Blacksmith.Quest.Type() goes through the MineQuest seam
//     (MineEntrance.h); without a provider paint refuses before the branches.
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

class MineGiantRoom : public MineCaveRoom {
public:
	MineGiantRoom();
	~MineGiantRoom() override = default;

	// Java: @Override public float[] sizeCatProbs() (:45-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int mobSpawnWeight() (:55-59).
	// C++ SHADOW of the non-virtual StandardRoom::mobSpawnWeight.
	int mobSpawnWeight() const;

	// Java: @Override public void paint(Level level) (:62-147)
	void paint(Level& level) override;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected float fill() (:50-52)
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
