// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// RegionDecoPatchRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RegionDecoPatchRoom.java (75 lines)
//
// WHAT THIS IS: a PatchRoom that paints its random patch with REGION_DECO
// terrain. The fill grows from ~20% at 4x4 to ~30% at 10x10, clustering is 1,
// and the patch retries until every open cell is reachable from a door when
// the room has connections.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class RegionDecoPatchRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"RegionDecoPatchRoom";

	// Java: @Override public int minHeight()/minWidth() (:31-39)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void paint(Level level) (:63-73)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected float fill() (:41-46)
	float fill() const override;
	// Java: @Override protected int clustering() (:48-51)
	int clustering() const override;
	// Java: @Override protected boolean ensurePath() (:53-56)
	bool ensurePath() const override;
	// Java: @Override protected boolean cleanEdges() (:58-61)
	bool cleanEdges() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
