// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SegmentedRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/SegmentedRoom.java (116 lines)
//
// WHAT THIS IS: a standard room whose interior is recursively split by walls
// with two-cell gaps, so the floor is a set of connected segments.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class SegmentedRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SegmentedRoom";

	SegmentedRoom();

	// Java: @Override public int minWidth()/minHeight() (:34-41)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:44-46)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:49-60)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private void createWalls(Level level, Rect area) (:62-115)
	void createWalls(Level& level,
	                 const spd::game::com::watabou::utils::Rect& area);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
