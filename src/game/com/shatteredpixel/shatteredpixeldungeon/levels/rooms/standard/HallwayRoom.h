// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.HallwayRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/HallwayRoom.java (158 lines)
//
// WHAT THIS IS: a plain room that only merges with other HallwayRooms, drawing
// EMPTY_SP corridors from every door to a central 3x3 connection space. The
// centre cell becomes an entrance/exit marker or a statue/pedestal decoration.
//
// GUARDED (unported dependency, no silent skip):
//   * Carpet (tiles/custom/Carpet) is not ported. It is a purely visual
//     CustomTilemap (its overrideTile calls only affect rendering), so the
//     terrain paint -- the real level state -- is done exactly as Java does and
//     the `level.customTiles.add(carpet)` line is omitted with a comment, the
//     GooBossRoom/GooNest precedent for visual-only classes.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class HallwayRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"HallwayRoom";

	// Java: @Override public int minWidth()/minHeight() (:37-45)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:47-50)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                    int mergeTerrain) (:52-56)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& merge,
	           int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:58-127)
	void paint(Level& level) override;

	// -fno-rtti type test: `instanceof HallwayRoom` in canMerge.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected Rect getConnectionSpace() (:131-138)
	spd::game::com::watabou::utils::Rect getConnectionSpace();

	// Java: protected final Point getDoorCenter() (:141-156)
	spd::game::com::watabou::utils::Point getDoorCenter();
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
