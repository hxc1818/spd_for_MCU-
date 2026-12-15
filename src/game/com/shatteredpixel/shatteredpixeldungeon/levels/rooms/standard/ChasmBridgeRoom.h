// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmBridgeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/ChasmBridgeRoom.java (36 lines)
//
// WHAT THIS IS: the chasm variant of StandardBridgeRoom -- a bridge over a
// chasm space, at most 2 tiles wide when the room dimension is at least 7.
//
// GUARDED (unported dependency, loud fallback):
//   * Java extends StandardBridgeRoom, which is not ported at 552dd2c. This
//     class derives directly from StandardRoom and ports the pieces that do
//     not need the base (min size clamp, canMerge, maxBridgeWidth, spaceTile,
//     bridgeTile); paint() refuses loudly rather than inventing the bridge
//     layout. canPlaceItem/canPlaceCharacter fall back to the inherited
//     predicates, which is exactly Java's answer while spaceRect is null (it
//     is only ever assigned by the unported paint()).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class ChasmBridgeRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"ChasmBridgeRoom";

	// Java: @Override public int minWidth()/minHeight() from
	// StandardBridgeRoom (:38-46).
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) from
	// StandardBridgeRoom (:48-52).
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceItem/Character(Point p, Level l)
	// from StandardBridgeRoom (:54-62).
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public void paint(Level level) from StandardBridgeRoom
	// (:68-174) -- loud fallback, see the header.
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int maxBridgeWidth(int roomDimension) (:28-30)
	int maxBridgeWidth(int roomDimension);
	// Java: protected int spaceTile() (:32-34)
	int spaceTile();
	// Java: protected int bridgeTile() from StandardBridgeRoom (:180-183)
	int bridgeTile();
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
