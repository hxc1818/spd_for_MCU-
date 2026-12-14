// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.FigureEightBuilder
// (SPN v4.0.3). See FigureEightBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"

#include <cmath>

#include "compat/java_string.h"
#include "compat/java_math.h"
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

FigureEightBuilder& FigureEightBuilder::setLoopShape(int exponent,
                                                     float intensity,
                                                     float offset) {
	curveExponent = spd::Math::abs(exponent);
	curveIntensity = std::fmod(intensity, 1.0f);
	curveOffset = std::fmod(offset, 0.5f);
	return *this;
}

FigureEightBuilder& FigureEightBuilder::setLandmarkRoom(
	const RoomRef& room) {
	landmarkRoom = room;
	return *this;
}

float FigureEightBuilder::targetAngle(float percentAlong) {
	percentAlong += curveOffset;
	return 360.0f *
	       static_cast<float>(curveIntensity * curveEquation(percentAlong) +
	                          (1.0f - curveIntensity) * percentAlong -
	                          curveOffset);
}

double FigureEightBuilder::curveEquation(double x) {
	const int twiceExp = 2 * curveExponent;
	return spd::Math::pow(4.0, static_cast<double>(twiceExp)) *
	           spd::Math::pow(std::fmod(x, 0.5) - 0.25,
	                          static_cast<double>(twiceExp + 1)) +
	       0.25 + 0.5 * spd::Math::floor(2.0 * x);
}

bool FigureEightBuilder::build(RoomList& rooms) {
	setupRooms(rooms);

	if (landmarkRoom == nullptr) {
		// prefer large and giant standard rooms over others
		for (const RoomRef& r : mainPathRooms) {
			if (r->maxConnections(Room::ALL) >= 4 &&
			    (landmarkRoom == nullptr ||
			     landmarkRoom->minWidth() * landmarkRoom->minHeight() <
				     r->minWidth() * r->minHeight())) {
				landmarkRoom = r;
			}
		}
		// add another room to the path to compensate
		if (!multiConnections.isEmpty()) {
			mainPathRooms.add(multiConnections.remove(0));
		}
	}
	if (landmarkRoom == nullptr) {
		// Java would NPE on mainPathRooms.remove(null)? remove(null) is legal,
		// but the later landmarkRoom.setSize() would NPE. Abort like Java.
		spd::throwJavaException(
			"NullPointerException",
			"FigureEightBuilder::build: no landmark room available");
	}
	mainPathRooms.remove(landmarkRoom);
	multiConnections.remove(landmarkRoom);

	float startAngle = Random::Float(0.0f, 360.0f);

	int roomsOnFirstLoop = mainPathRooms.size() / 2;
	if (mainPathRooms.size() % 2 == 1) roomsOnFirstLoop += Random::Int(2);

	RoomList roomsToLoop = mainPathRooms;

	RoomList firstLoopTemp;
	firstLoopTemp.add(landmarkRoom);
	for (int i = 0; i < roomsOnFirstLoop; i++) {
		firstLoopTemp.add(roomsToLoop.remove(0));
	}
	firstLoopTemp.add((firstLoopTemp.size() + 1) / 2, entrance);

	std::vector<float> pathTunnels = pathTunnelChances;

	firstLoop.clear();
	for (const RoomRef& r : firstLoopTemp) {
		firstLoop.add(r);

		int tunnels = Random::chances(pathTunnels);
		if (tunnels == -1) {
			pathTunnels = pathTunnelChances;
			tunnels = Random::chances(pathTunnels);
		}
		if (tunnels == -1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"FigureEightBuilder::build: no tunnel chance");
		}
		pathTunnels[static_cast<size_t>(tunnels)]--;

		for (int j = 0; j < tunnels; j++) {
			firstLoop.add(ConnectionRoom::createRoom());
		}
	}

	RoomList secondLoopTemp;
	secondLoopTemp.add(landmarkRoom);
	secondLoopTemp.addAll(roomsToLoop);
	if (exit != nullptr) {
		secondLoopTemp.add((secondLoopTemp.size() + 1) / 2, exit);
	}

	secondLoop.clear();
	for (const RoomRef& r : secondLoopTemp) {
		secondLoop.add(r);

		int tunnels = Random::chances(pathTunnels);
		if (tunnels == -1) {
			pathTunnels = pathTunnelChances;
			tunnels = Random::chances(pathTunnels);
		}
		if (tunnels == -1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"FigureEightBuilder::build: no tunnel chance");
		}
		pathTunnels[static_cast<size_t>(tunnels)]--;

		for (int j = 0; j < tunnels; j++) {
			secondLoop.add(ConnectionRoom::createRoom());
		}
	}

	landmarkRoom->setSize();
	landmarkRoom->setPos(0, 0);

	Room* prev = landmarkRoom.get();
	float angle;
	for (int i = 1; i < firstLoop.size(); i++) {
		const RoomRef r = firstLoop.get(i);
		angle = startAngle + targetAngle(static_cast<float>(i) /
		                                 static_cast<float>(firstLoop.size()));
		if (placeRoom(rooms, *prev, *r, angle) != -1.0f) {
			prev = r.get();
			if (!rooms.contains(r)) {
				rooms.add(r);
			}
		} else {
			return false;
		}
	}

	while (!prev->connect(*landmarkRoom)) {
		const spd::Ref<ConnectionRoom> c = ConnectionRoom::createRoom();
		if (placeRoom(rooms, *prev, *c, angleBetweenRooms(*prev, *landmarkRoom)) ==
		    -1.0f) {
			return false;
		}
		firstLoop.add(c);
		rooms.add(c);
		prev = c.get();
	}

	prev = landmarkRoom.get();
	startAngle += 180.0f;
	for (int i = 1; i < secondLoop.size(); i++) {
		const RoomRef r = secondLoop.get(i);
		angle = startAngle + targetAngle(static_cast<float>(i) /
		                                 static_cast<float>(secondLoop.size()));
		if (placeRoom(rooms, *prev, *r, angle) != -1.0f) {
			prev = r.get();
			if (!rooms.contains(r)) {
				rooms.add(r);
			}
		} else {
			return false;
		}
	}

	while (!prev->connect(*landmarkRoom)) {
		const spd::Ref<ConnectionRoom> c = ConnectionRoom::createRoom();
		if (placeRoom(rooms, *prev, *c, angleBetweenRooms(*prev, *landmarkRoom)) ==
		    -1.0f) {
			return false;
		}
		secondLoop.add(c);
		rooms.add(c);
		prev = c.get();
	}

	if (shop != nullptr) {
		float shopAngle;
		int tries = 10;
		do {
			shopAngle =
				placeRoom(rooms, *entrance, *shop, Random::Float(360.0f));
			tries--;
		} while (shopAngle == -1.0f && tries >= 0);
		if (shopAngle == -1.0f) return false;
	}

	hasFirstLoopCenter = true;
	firstLoopCenter = spd::game::com::watabou::utils::PointF();
	for (const RoomRef& r : firstLoop) {
		firstLoopCenter.x += static_cast<float>(r->left + r->right) / 2.0f;
		firstLoopCenter.y += static_cast<float>(r->top + r->bottom) / 2.0f;
	}
	firstLoopCenter.x /= static_cast<float>(firstLoop.size());
	firstLoopCenter.y /= static_cast<float>(firstLoop.size());

	hasSecondLoopCenter = true;
	secondLoopCenter = spd::game::com::watabou::utils::PointF();
	for (const RoomRef& r : secondLoop) {
		secondLoopCenter.x += static_cast<float>(r->left + r->right) / 2.0f;
		secondLoopCenter.y += static_cast<float>(r->top + r->bottom) / 2.0f;
	}
	secondLoopCenter.x /= static_cast<float>(secondLoop.size());
	secondLoopCenter.y /= static_cast<float>(secondLoop.size());

	RoomList branchable = firstLoop;
	branchable.addAll(secondLoop);
	// remove once so it isn't present twice
	branchable.remove(landmarkRoom);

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

float FigureEightBuilder::randomBranchAngle(Room& r) {
	bool inFirstLoop = false;
	for (const RoomRef& fr : firstLoop) {
		if (fr.get() == &r) {
			inFirstLoop = true;
			break;
		}
	}
	const spd::game::com::watabou::utils::PointF* center = nullptr;
	if (inFirstLoop) {
		center = hasFirstLoopCenter ? &firstLoopCenter : nullptr;
	} else {
		center = hasSecondLoopCenter ? &secondLoopCenter : nullptr;
	}
	if (center == nullptr) {
		return RegularBuilder::randomBranchAngle(r);
	}
	// generate four angles randomly and return the one which points closer
	// to the center
	float toCenter = angleBetweenPoints(
		spd::game::com::watabou::utils::PointF(
			static_cast<float>(r.left + r.right) / 2.0f,
			static_cast<float>(r.top + r.bottom) / 2.0f),
		*center);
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
