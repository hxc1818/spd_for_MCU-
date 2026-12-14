// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.RegularBuilder
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   builders/RegularBuilder.java (247 lines)
//
// WHAT THIS IS: the shared half of the loop/line builders -- room setup
// (entrance/exit/shop singled out, the rest split into multi/single
// connections), main-path selection, and branch creation with tunnel rooms.
//
// RNG ORDER: setupRooms does weightRooms, shuffle, dedupe, shuffle (both
// shuffles draw); createBranches draws one element, then one chances() per
// branch connection budget, then placeRoom/randomBranchAngle draws. All in
// Java's order.
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

class RegularBuilder : public Builder {
public:
	RegularBuilder() = default;
	~RegularBuilder() override = default;

	RegularBuilder& setPathVariance(float var);
	RegularBuilder& setPathLength(float len, const std::vector<float>& jitter);
	RegularBuilder& setTunnelLength(const std::vector<float>& path,
	                                const std::vector<float>& branch);
	RegularBuilder& setExtraConnectionChance(float chance);

protected:
	// *** Parameter values for level building logic ***
	float pathVariance = 45.0f;
	float pathLength = 0.25f;
	std::vector<float> pathLenJitterChances = {0, 0, 0, 1};
	std::vector<float> pathTunnelChances = {2, 2, 1};
	std::vector<float> branchTunnelChances = {1, 1, 0};
	float extraConnectionChance = 0.30f;

	// *** Room Setup ***
	// Java holds plain references; Ref keeps the shared-ownership spelling of
	// the room graph (the level's room list is the owner).
	RoomRef entrance;
	RoomRef exit;
	RoomRef shop;

	RoomList mainPathRooms;
	RoomList multiConnections;
	RoomList singleConnections;

	// Java: protected void setupRooms(ArrayList<Room> rooms)
	void setupRooms(RoomList& rooms);

	// Java: protected void weightRooms(ArrayList<Room> rooms)
	void weightRooms(RoomList& rooms);

	// Java: protected boolean createBranches(ArrayList<Room> rooms,
	//         ArrayList<Room> branchable, ArrayList<Room> roomsToBranch,
	//         float[] connChances)
	bool createBranches(RoomList& rooms, RoomList& branchable,
	                    RoomList& roomsToBranch,
	                    const std::vector<float>& connChances);

	// Java: protected float randomBranchAngle(Room r)
	virtual float randomBranchAngle(rooms::Room& r);
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
