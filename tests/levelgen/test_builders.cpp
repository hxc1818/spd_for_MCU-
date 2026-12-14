// Builder geometry smoke test.
//
// A full builder golden is not possible in this batch: the only Java-golden
// room table that can run end-to-end is ConnectionRoom's (covered by
// test_connection_rooms.cpp), and a Loop/FigureEight golden would need the
// whole room family. This test pins the parts that are pure or deterministic:
//   * angleBetweenPoints' exact float results for the four cardinal directions
//     (Java's double math with the float constant A);
//   * findFreeSpace shrinking against a collider, and consuming RNG only on
//     the width/height tie;
//   * placeRoom placing and connecting a room, repeatable for a fixed seed.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace builders = levels::builders;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::PointF;
using watabou::Rect;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

class PlainRoom : public rooms::Room {
public:
	// Room's base min/max are -1 ("unspecified"); a concrete builder needs
	// real bounds for setSizeWithLimit.
	int minWidth() const override { return 1; }
	int maxWidth() const override { return 8; }
	int minHeight() const override { return 1; }
	int maxHeight() const override { return 8; }

	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.testbuilders.PlainRoom";
	}
};

class TestBuilder : public builders::Builder {
public:
	bool build(builders::RoomList& roomList) override {
		(void)roomList;
		return true;
	}
	using builders::Builder::angleBetweenPoints;
	using builders::Builder::findFreeSpace;
	using builders::Builder::placeRoom;
};

int64_t probe() {
	return watabou::Random::Long();
}

struct FreeSpaceResult {
	Rect rect;
	int64_t probe = 0;
};

FreeSpaceResult runFreeSpace(int64_t seed) {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(seed);

	builders::RoomList collision;
	collision.add(spd::makeRef<PlainRoom>());
	collision.vec()[0]->set(5, 0, 8, 8);

	FreeSpaceResult result;
	result.rect = TestBuilder::findFreeSpace(Point(2, 2), collision, 10);
	result.probe = probe();
	watabou::Random::popGenerator();
	return result;
}

struct PlaceResult {
	float angle = 0.0f;
	Rect next;
	bool connected = false;
	int64_t probe = 0;
};

PlaceResult runPlace(int64_t seed) {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(seed);

	builders::RoomList collision;
	PlainRoom prev;
	PlainRoom next;
	prev.set(0, 0, 6, 6);
	next.set(0, 0, 0, 0);
	collision.add(spd::makeRef<PlainRoom>());
	collision.vec()[0]->set(100, 100, 110, 110);

	PlaceResult result;
	result.angle = TestBuilder::placeRoom(collision, prev, next, 90.0f);
	result.next.set(next.left, next.top, next.right, next.bottom);
	result.connected = next.connected.containsKey(&prev);
	result.probe = probe();
	watabou::Random::popGenerator();
	return result;
}

}  // namespace

int main() {
	// angleBetweenPoints: Java's formula gives 180 for "to is above",
	// 0 for below, 90 right and -90 left (the y axis grows downward in the
	// level coordinate system).
	{
		const PointF origin(0.0f, 0.0f);
		check(TestBuilder::angleBetweenPoints(origin, PointF(0.0f, 1.0f)) ==
		          180.0f,
		      "angle up == 180");
		check(TestBuilder::angleBetweenPoints(origin, PointF(1.0f, 0.0f)) == 90.0f,
		      "angle right == 90");
		check(TestBuilder::angleBetweenPoints(origin, PointF(0.0f, -1.0f)) ==
		          0.0f,
		      "angle down == 0");
		check(TestBuilder::angleBetweenPoints(origin, PointF(-1.0f, 0.0f)) ==
		          -90.0f,
		      "angle left == -90");
	}

	// findFreeSpace: the collider's left edge limits the space, and the
	// result is seed-deterministic.
	{
		const FreeSpaceResult a = runFreeSpace(0x5EED);
		const FreeSpaceResult b = runFreeSpace(0x5EED);
		check(a.rect.right <= 5, "findFreeSpace stops at the collider");
		check(a.rect.left >= 2 - 10 && a.rect.right >= 2,
		      "findFreeSpace contains the start");
		check(a.rect.left == b.rect.left && a.rect.top == b.rect.top &&
		          a.rect.right == b.rect.right &&
		          a.rect.bottom == b.rect.bottom,
		      "findFreeSpace repeatable");
		check(a.probe == b.probe, "findFreeSpace RNG repeatable");
	}

	// placeRoom: places and connects next to prev, repeatably.
	{
		const PlaceResult a = runPlace(0x5EED);
		const PlaceResult b = runPlace(0x5EED);
		check(a.angle != -1.0f, "placeRoom succeeds");
		check(a.connected, "placeRoom connects the two rooms");
		check(a.angle == b.angle, "placeRoom angle repeatable");
		check(a.next.left == b.next.left && a.next.top == b.next.top &&
		          a.next.right == b.next.right &&
		          a.next.bottom == b.next.bottom,
		      "placeRoom rect repeatable");
		check(a.probe == b.probe, "placeRoom RNG repeatable");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("builders: %d checks passed\n", g_checks);
	return 0;
}
