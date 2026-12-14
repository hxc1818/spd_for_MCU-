// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.LoopBuilder
// (SPN v4.0.3). See LoopBuilder.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LoopBuilder.h"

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

LoopBuilder& LoopBuilder::setLoopShape(int exponent, float intensity,
                                       float offset) {
	curveExponent = spd::Math::abs(exponent);
	curveIntensity = std::fmod(intensity, 1.0f);
	curveOffset = std::fmod(offset, 0.5f);
	return *this;
}

float LoopBuilder::targetAngle(float percentAlong) {
	percentAlong += curveOffset;
	return 360.0f *
	       static_cast<float>(curveIntensity * curveEquation(percentAlong) +
	                          (1.0f - curveIntensity) * percentAlong -
	                          curveOffset);
}

double LoopBuilder::curveEquation(double x) {
	const int twiceExp = 2 * curveExponent;
	return spd::Math::pow(4.0, static_cast<double>(twiceExp)) *
	           spd::Math::pow(std::fmod(x, 0.5) - 0.25,
	                          static_cast<double>(twiceExp + 1)) +
	       0.25 + 0.5 * spd::Math::floor(2.0 * x);
}

bool LoopBuilder::build(RoomList& rooms) {
	setupRooms(rooms);

	if (entrance == nullptr) {
		return false;
	}

	entrance->setSize();
	entrance->setPos(0, 0);

	const float startAngle = Random::Float(0.0f, 360.0f);

	mainPathRooms.add(0, entrance);
	if (exit != nullptr) {
		mainPathRooms.add((mainPathRooms.size() + 1) / 2, exit);
	}

	RoomList loop;
	std::vector<float> pathTunnels = pathTunnelChances;
	for (const RoomRef& r : mainPathRooms) {
		loop.add(r);

		int tunnels = Random::chances(pathTunnels);
		if (tunnels == -1) {
			pathTunnels = pathTunnelChances;
			tunnels = Random::chances(pathTunnels);
		}
		if (tunnels == -1) {
			// Java: pathTunnels[-1] -> AIOOBE.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"LoopBuilder::build: no tunnel chance");
		}
		pathTunnels[static_cast<size_t>(tunnels)]--;

		for (int j = 0; j < tunnels; j++) {
			loop.add(ConnectionRoom::createRoom());
		}
	}

	Room* prev = entrance.get();
	float angle;
	for (int i = 1; i < loop.size(); i++) {
		const RoomRef r = loop.get(i);
		angle = startAngle + targetAngle(static_cast<float>(i) /
		                                 static_cast<float>(loop.size()));
		if (placeRoom(rooms, *prev, *r, angle) != -1.0f) {
			prev = r.get();
			if (!rooms.contains(r)) {
				rooms.add(r);
			}
		} else {
			// FIXME this is lazy, there are ways to do this without relying
			// on chance (Java comment)
			return false;
		}
	}

	// FIXME this is still fairly chance reliant (Java comment)
	while (!prev->connect(*entrance)) {
		const spd::Ref<ConnectionRoom> c = ConnectionRoom::createRoom();
		if (placeRoom(loop, *prev, *c, angleBetweenRooms(*prev, *entrance)) ==
		    -1.0f) {
			return false;
		}
		loop.add(c);
		rooms.add(c);
		prev = c.get();
	}

	if (shop != nullptr) {
		float shopAngle;
		int tries = 10;
		do {
			shopAngle = placeRoom(loop, *entrance, *shop, Random::Float(360.0f));
			tries--;
		} while (shopAngle == -1.0f && tries >= 0);
		if (shopAngle == -1.0f) return false;
	}

	hasLoopCenter = true;
	loopCenter = spd::game::com::watabou::utils::PointF();
	for (const RoomRef& r : loop) {
		loopCenter.x += static_cast<float>(r->left + r->right) / 2.0f;
		loopCenter.y += static_cast<float>(r->top + r->bottom) / 2.0f;
	}
	loopCenter.x /= static_cast<float>(loop.size());
	loopCenter.y /= static_cast<float>(loop.size());

	RoomList branchable = loop;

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

float LoopBuilder::randomBranchAngle(Room& r) {
	if (!hasLoopCenter) {
		return RegularBuilder::randomBranchAngle(r);
	}
	// generate four angles randomly and return the one which points closer
	// to the center
	float toCenter = angleBetweenPoints(
		spd::game::com::watabou::utils::PointF(
			static_cast<float>(r.left + r.right) / 2.0f,
			static_cast<float>(r.top + r.bottom) / 2.0f),
		loopCenter);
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
