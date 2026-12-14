// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.LineBuilder
// (SPN v4.0.3). See LineBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LineBuilder.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

using spd::game::com::watabou::utils::Random;
using rooms::Room;
using rooms::connection::ConnectionRoom;

bool LineBuilder::build(RoomList& rooms) {
	setupRooms(rooms);

	if (entrance == nullptr) {
		return false;
	}

	const float direction = Random::Float(0.0f, 360.0f);
	RoomList branchable;

	entrance->setSize();
	entrance->setPos(0, 0);

	mainPathRooms.add(0, entrance);
	if (exit != nullptr) mainPathRooms.add(exit);

	if (shop != nullptr) {
		placeRoom(rooms, *entrance, *shop, direction + 180.0f);
	}

	Room* prev = entrance.get();

	std::vector<float> pathTunnels = pathTunnelChances;
	for (int i = 1; i < mainPathRooms.size(); i++) {
		const RoomRef r = mainPathRooms.get(i);

		int tunnels = Random::chances(pathTunnels);
		if (tunnels == -1) {
			pathTunnels = pathTunnelChances;
			tunnels = Random::chances(pathTunnels);
		}
		if (tunnels == -1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"LineBuilder::build: no tunnel chance");
		}
		pathTunnels[static_cast<size_t>(tunnels)]--;

		for (int j = 0; j < tunnels; j++) {
			const spd::Ref<ConnectionRoom> t = ConnectionRoom::createRoom();
			placeRoom(rooms, *prev, *t,
			          direction +
			              Random::Float(-pathVariance, pathVariance));
			branchable.add(t);
			rooms.add(t);
			prev = t.get();
		}

		placeRoom(rooms, *prev, *r,
		          direction + Random::Float(-pathVariance, pathVariance));
		branchable.add(r);
		prev = r.get();
	}

	RoomList roomsToBranch;
	roomsToBranch.addAll(multiConnections);
	roomsToBranch.addAll(singleConnections);
	weightRooms(branchable);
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

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
