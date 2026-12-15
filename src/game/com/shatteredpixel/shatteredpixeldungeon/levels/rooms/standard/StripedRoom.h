// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StripedRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StripedRoom.java (74 lines)
//
// WHAT THIS IS: a standard room of alternating stripes. Normal rooms stripe in
// one direction with high grass; large rooms fill concentric layers. Merging
// two StripedRooms upgrades the merge terrain to special floor instead of
// plain floor.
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

class StripedRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"StripedRoom";

	StripedRoom();

	// Java: @Override public float[] sizeCatProbs() (:34-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                  int mergeTerrain) (:39-46)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& merge,
	           int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:49-73)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti `other instanceof StripedRoom` in merge().
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
