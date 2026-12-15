// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// SegmentedLibraryRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/SegmentedLibraryRoom.java (137 lines)
//
// WHAT THIS IS: a bookshelf-lined standard room whose interior is recursively
// split by bookshelf walls with one-cell gaps, and whose leftover areas get a
// carpet decoration.
//
// CARPET DEPENDENCY: tiles/custom/Carpet is not ported at 552dd2c, so the
// cosmetic level.customTiles entries are omitted (documented at each site in
// the .cpp). The carpet never changes level.map, so the terrain result is
// identical; integration must port Carpet and re-add the entries.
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

class SegmentedLibraryRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SegmentedLibraryRoom";

	SegmentedLibraryRoom();

	// Java: @Override public float[] sizeCatProbs() (:36-38)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:41-75)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private void createWalls(Level level, Rect area) (:77-135)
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
