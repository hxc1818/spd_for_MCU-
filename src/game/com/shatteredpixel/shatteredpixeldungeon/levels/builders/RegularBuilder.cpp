// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.RegularBuilder
// (SPN v4.0.3). See RegularBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/RegularBuilder.h"

#include <cstring>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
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
using rooms::standard::StandardRoom;

namespace {

constexpr const char* kSecretRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRoom";
constexpr const char* kShopRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ShopRoom";

// Java's `(StandardRoom) r`: a checked downcast. RTTI is banned, so the
// isInstanceOf chain decides and a mismatch is Java's ClassCastException.
StandardRoom& asStandardRoom(Room& r) {
	if (!r.isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
		spd::throwJavaException(
			"ClassCastException", "RegularBuilder: %s is not a StandardRoom",
			r.javaClassName());
	}
	return static_cast<StandardRoom&>(r);
}

}  // namespace

RegularBuilder& RegularBuilder::setPathVariance(float var) {
	pathVariance = var;
	return *this;
}

RegularBuilder& RegularBuilder::setPathLength(float len,
                                              const std::vector<float>& jitter) {
	pathLength = len;
	pathLenJitterChances = jitter;
	return *this;
}

RegularBuilder& RegularBuilder::setTunnelLength(
	const std::vector<float>& path, const std::vector<float>& branch) {
	pathTunnelChances = path;
	branchTunnelChances = branch;
	return *this;
}

RegularBuilder& RegularBuilder::setExtraConnectionChance(float chance) {
	extraConnectionChance = chance;
	return *this;
}

// Java: protected void setupRooms(ArrayList<Room> rooms) (:89-130)
void RegularBuilder::setupRooms(RoomList& rooms) {
	for (const RoomRef& r : rooms) {
		r->setEmpty();
	}

	entrance = exit = shop = nullptr;
	mainPathRooms.clear();
	singleConnections.clear();
	multiConnections.clear();
	for (const RoomRef& r : rooms) {
		if (r->isEntrance()) {
			entrance = r;
		} else if (r->isExit()) {
			exit = r;
		} else if (r->isInstanceOf(kShopRoom) &&
		           r->maxConnections(Room::ALL) == 1) {
			shop = r;
		} else if (r->maxConnections(Room::ALL) > 1) {
			multiConnections.add(r);
		} else if (r->maxConnections(Room::ALL) == 1) {
			singleConnections.add(r);
		}
	}

	// weight larger rooms to be much more likely to appear in the main loop,
	// by placing them earlier in the multiconnections list
	weightRooms(multiConnections);
	Random::shuffle(multiConnections.vec());
	// LinkedHashSet: keep the first occurrence of each identity.
	{
		RoomList unique;
		for (const RoomRef& r : multiConnections) {
			if (!unique.contains(r)) unique.add(r);
		}
		multiConnections = unique;
	}
	// shuffle one more time to ensure that the actual ordering of the path
	// doesn't put big rooms early
	Random::shuffle(multiConnections.vec());

	const int roomsOnMainPath =
		spd::Math::toInt(static_cast<float>(multiConnections.size()) *
		                 pathLength) +
		Random::chances(pathLenJitterChances);

	int remaining = roomsOnMainPath;
	while (remaining > 0 && !multiConnections.isEmpty()) {
		const RoomRef r = multiConnections.remove(0);
		if (r->isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
			remaining -= asStandardRoom(*r).sizeFactor();
		} else {
			remaining--;
		}
		mainPathRooms.add(r);
	}
}

// Java: protected void weightRooms(ArrayList<Room> rooms) (:134-141)
void RegularBuilder::weightRooms(RoomList& rooms) {
	// Java iterates rooms.toArray(new Room[0]) -- a snapshot -- and appends.
	const std::vector<RoomRef> snapshot = rooms.toArray();
	for (const RoomRef& r : snapshot) {
		if (r->isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
			const int weight = asStandardRoom(*r).connectionWeight();
			for (int i = 1; i < weight; i++) {
				rooms.add(r);
			}
		}
	}
}

// Java: protected boolean createBranches(ArrayList<Room> rooms,
//         ArrayList<Room> branchable, ArrayList<Room> roomsToBranch,
//         float[] connChances) (:145-241)
bool RegularBuilder::createBranches(RoomList& rooms, RoomList& branchable,
                                    RoomList& roomsToBranch,
                                    const std::vector<float>& connChances) {
	int i = 0;
	float angle = 0.0f;
	int tries;
	Room* curr = nullptr;
	RoomList connectingRoomsThisBranch;
	int failedBranchAttempts = 0;
	std::vector<float> connectionChances = connChances;
	while (i < roomsToBranch.size()) {
		if (failedBranchAttempts > 100) {
			return false;
		}

		const RoomRef r = roomsToBranch.get(i);

		connectingRoomsThisBranch.clear();

		do {
			if (branchable.isEmpty()) {
				// Java: Random.element on an empty list -> AIOOBE.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"RegularBuilder::createBranches: empty branchable");
			}
			curr = Random::element(branchable.vec())->get();
		} while (r->isInstanceOf(kSecretRoom) &&
		         curr->isInstanceOf(ConnectionRoom::JAVA_CLASS_NAME));

		int connectingRooms = Random::chances(connectionChances);
		if (connectingRooms == -1) {
			connectionChances = connChances;
			connectingRooms = Random::chances(connectionChances);
		}
		if (connectingRooms == -1) {
			// Java: connectionChances[-1] -> AIOOBE.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"RegularBuilder::createBranches: no connection chance");
		}
		connectionChances[static_cast<size_t>(connectingRooms)]--;

		for (int j = 0; j < connectingRooms; j++) {
			RoomRef t;
			if (r->isInstanceOf(kSecretRoom)) {
				// Java: new MazeConnectionRoom()
				spd::throwJavaException(
					"UnsupportedOperationException",
					"RegularBuilder::createBranches: MazeConnectionRoom is not "
					"ported (SecretRoom branch)");
			} else {
				t = ConnectionRoom::createRoom();
			}
			tries = 3;

			do {
				angle = placeRoom(rooms, *curr, *t, randomBranchAngle(*curr));
				tries--;
			} while (angle == -1.0f && tries > 0);

			if (angle == -1.0f) {
				t->clearConnections();
				for (const RoomRef& c : connectingRoomsThisBranch) {
					c->clearConnections();
					rooms.remove(c);
				}
				connectingRoomsThisBranch.clear();
				break;
			} else {
				connectingRoomsThisBranch.add(t);
				rooms.add(t);
			}

			curr = t.get();
		}

		if (connectingRoomsThisBranch.size() != connectingRooms) {
			failedBranchAttempts++;
			continue;
		}

		tries = 10;

		do {
			angle = placeRoom(rooms, *curr, *r, randomBranchAngle(*curr));
			tries--;
		} while (angle == -1.0f && tries > 0);

		if (angle == -1.0f) {
			r->clearConnections();
			for (const RoomRef& t : connectingRoomsThisBranch) {
				t->clearConnections();
				rooms.remove(t);
			}
			connectingRoomsThisBranch.clear();
			failedBranchAttempts++;
			continue;
		}

		for (const RoomRef& c : connectingRoomsThisBranch) {
			if (Random::Int(3) <= 1) branchable.add(c);
		}
		if (r->maxConnections(Room::ALL) > 1 && Random::Int(3) == 0) {
			if (r->isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
				const int weight = asStandardRoom(*r).connectionWeight();
				for (int j = 0; j < weight; j++) {
					branchable.add(r);
				}
			} else {
				branchable.add(r);
			}
		}

		i++;
	}

	return true;
}

// Java: protected float randomBranchAngle( Room r ) (:243-245)
float RegularBuilder::randomBranchAngle(Room& r) {
	(void)r;
	return Random::Float(360.0f);
}

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
