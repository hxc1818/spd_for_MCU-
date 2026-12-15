// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmBridgeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/ChasmBridgeRoom.java (36 lines) on StandardBridgeRoom.
//
// WHAT THIS IS: the chasm variant of StandardBridgeRoom -- a bridge over a
// chasm space, at most 2 tiles wide when the room dimension is at least 7.
// StandardBridgeRoom owns the layout (paint, space/bridge rects, placement
// predicates); this class only picks the space terrain and bridge width.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardBridgeRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class ChasmBridgeRoom : public StandardBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"ChasmBridgeRoom";

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int maxBridgeWidth(int roomDimension) (:28-30)
	int maxBridgeWidth(int roomDimension) override;
	// Java: protected int spaceTile() (:32-34)
	int spaceTile() override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
