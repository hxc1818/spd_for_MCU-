// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.BranchesBuilder
// (SPN v4.0.3). See BranchesBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/BranchesBuilder.h"

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using rooms::Room;
using rooms::connection::ConnectionRoom;

bool BranchesBuilder::build(RoomList& rooms) {
	setupRooms(rooms);

	if (entrance == nullptr) {
		return false;
	}

	RoomList branchable;

	entrance->setSize();
	entrance->setPos(0, 0);
	branchable.add(entrance);

	if (shop != nullptr) {
		placeRoom(branchable, *entrance, *shop, Random::Float(360.0f));
	}

	// we place up to 2 or 3 main path rooms first so that levelgen has a
	// starting point for branches
	const int mainBranchRooms =
		spd::Math::max(Random::Int(2, 3), mainPathRooms.size());
	std::vector<float> pathTunnels = pathTunnelChances;
	for (int i = 1; i < mainBranchRooms; i++) {
		Room* prev = entrance.get();
		if (mainPathRooms.isEmpty()) {
			spd::throwJavaException(
				"IndexOutOfBoundsException",
				"BranchesBuilder::build: mainPathRooms is empty");
		}
		const RoomRef r = mainPathRooms.get(0);

		int tunnels = Random::chances(pathTunnels);
		if (tunnels == -1) {
			pathTunnels = pathTunnelChances;
			tunnels = Random::chances(pathTunnels);
		}
		if (tunnels == -1) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "BranchesBuilder::build: no tunnel chance");
		}
		pathTunnels[static_cast<size_t>(tunnels)]--;

		for (int j = 0; j < tunnels; j++) {
			const spd::Ref<ConnectionRoom> t = ConnectionRoom::createRoom();
			float result;
			do {
				result = placeRoom(rooms, *prev, *t, Random::Float(360.0f));
			} while (result == -1.0f);
			branchable.add(t);
			rooms.add(t);
			prev = t.get();
		}

		float result;
		do {
			result = placeRoom(rooms, *prev, *r, Random::Float(360.0f));
		} while (result == -1.0f);
		branchable.add(r);
		mainPathRooms.remove(r);
	}

	RoomList roomsToBranch;
	roomsToBranch.addAll(mainPathRooms);
	roomsToBranch.addAll(multiConnections);
	if (exit != nullptr) roomsToBranch.add(exit);
	roomsToBranch.addAll(singleConnections);
	if (!createBranches(rooms, branchable, roomsToBranch, branchTunnelChances)) {
		return false;
	}

	findNeighbours(rooms);

	for (const RoomRef& r : rooms) {
		for (Room* n : r->neigbours) {
			if (!n->connected.containsKey(r.get()) &&
			    Random::Float() < extraConnectionChance) {
				r->connect(*n);
			}
		}
	}

	return true;
}

float BranchesBuilder::randomBranchAngle(Room& r) {
	const PointF entranceCenter(entrance->center());
	// generate four angles randomly and return the one which points closer
	// to the entrance
	float toCenter = angleBetweenPoints(
		PointF(static_cast<float>(r.left + r.right) / 2.0f,
		       static_cast<float>(r.top + r.bottom) / 2.0f),
		entranceCenter);
	if (toCenter < 0) toCenter += 360.0f;

	float currAngle = Random::Float(360.0f);
	for (int i = 0; i < 4; i++) {
		const float newAngle = Random::Float(360.0f);
		if (spd::Math::abs(toCenter - newAngle) <
		    spd::Math::abs(toCenter - currAngle)) {
			currAngle = newAngle;
		}
	}
	return currAngle;
}

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
