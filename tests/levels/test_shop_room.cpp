// Headless test for the ShopRoom port.
//
// WHAT THIS PINS
//   * Identity: the -fno-rtti instanceof chain (ShopRoom -> SpecialRoom ->
//     Room), the Java class name, and SpecialRoom's 10x10 size cap.
//   * Size: spacesNeeded() = stock + 4 sandbag spaces + 1 shopkeeper, and
//     minWidth()/minHeight() = max(7, (int)(sqrt(spaces) + 3)).
//   * Laziness: a second spacesNeeded() call must not regenerate the stock
//     (no extra RNG draws).
//   * paint() with an empty stock: wall perimeter, EMPTY_SP interior, REGULAR
//     doors, and no shopkeeper (the mob is not ported yet).
//   * canPlaceCharacter() is always false.
//   * generateItems(): the depth-specific armour plus the two ported
//     SmallRations at every shop depth, no null entries, and the shuffle's
//     pushed generator is popped again.
//   * Registry/bundle round-trip by the Java class name.
//
// No gtest: plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace special = rooms::special;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;

constexpr const char* kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";
constexpr const char* kSecretRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRoom";
constexpr const char* kLeatherArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.LeatherArmor";
constexpr const char* kMailArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.MailArmor";
constexpr const char* kScaleArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ScaleArmor";
constexpr const char* kPlateArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.PlateArmor";
constexpr const char* kSmallRationName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation";

// Minimal concrete Level: Level is abstract in Java too.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevels.ShopTestLevel";
	}

	void makeLevel(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Minimal concrete Room, used as the other end of a shop door.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.testlevels.ShopPlainRoom";
	}
};

// Exposes the protected seams the test needs without touching the game code.
class ExposedShopRoom : public special::ShopRoom {
public:
	static spd::ArrayList<spd::Ref<items::Item>> generate() {
		return ShopRoom::generateItems();
	}

	void setItems(const spd::ArrayList<spd::Ref<items::Item>>& stock) {
		itemsToSpawn = stock;
		itemsGenerated_ = true;
	}
};

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

// RAII seed: one pushed generator on top of the base, popped on exit.
struct Seeded {
	explicit Seeded(int64_t seed) {
		Random::resetGenerators();
		Random::pushGenerator(seed);
	}
	~Seeded() { Random::popGenerator(); }
	Seeded(const Seeded&) = delete;
	Seeded& operator=(const Seeded&) = delete;
};

spd::ArrayList<spd::Ref<items::Item>> filler(int n) {
	spd::ArrayList<spd::Ref<items::Item>> list;
	for (int i = 0; i < n; i++) list.add(spd::makeRef<items::Item>());
	return list;
}

int countOf(const spd::ArrayList<spd::Ref<items::Item>>& list,
            const char* javaName) {
	int n = 0;
	for (const spd::Ref<items::Item>& item : list) {
		if (item != nullptr && item->isInstanceOf(javaName)) n++;
	}
	return n;
}

int nullCount(const spd::ArrayList<spd::Ref<items::Item>>& list) {
	int n = 0;
	for (const spd::Ref<items::Item>& item : list) {
		if (item == nullptr) n++;
	}
	return n;
}

void testIdentity() {
	ExposedShopRoom room;
	check(room.isInstanceOf(special::ShopRoom::JAVA_CLASS_NAME),
	      "isInstanceOf(ShopRoom)");
	check(room.isInstanceOf(special::SpecialRoom::JAVA_CLASS_NAME),
	      "isInstanceOf(SpecialRoom)");
	check(room.isInstanceOf(kRoomName), "isInstanceOf(Room)");
	check(!room.isInstanceOf(kSecretRoomName), "a shop is not a SecretRoom");
	check(std::strcmp(room.javaClassName(),
	                  special::ShopRoom::JAVA_CLASS_NAME) == 0,
	      "javaClassName is the Java name");

	// Java inherits SpecialRoom's caps; the port pins them explicitly.
	checkEq(room.maxWidth(), 10, "maxWidth is SpecialRoom's 10");
	checkEq(room.maxHeight(), 10, "maxHeight is SpecialRoom's 10");
}

void testSizeFormula() {
	ExposedShopRoom room;

	room.setItems({});
	checkEq(room.spacesNeeded(), 5, "empty stock still reserves 4+1 spaces");
	checkEq(room.minWidth(), 7, "minWidth has a floor of 7");
	checkEq(room.minHeight(), 7, "minHeight has a floor of 7");

	// 17 items -> 22 spaces -> sqrt(22)=4.69 + 3 = 7.69 -> 7.
	room.setItems(filler(17));
	checkEq(room.spacesNeeded(), 22, "spacesNeeded = stock + 5");
	checkEq(room.minWidth(), 7, "minWidth truncates 7.69 to 7");

	// 26 items -> 31 spaces -> sqrt(31)=5.56 + 3 = 8.56 -> 8.
	room.setItems(filler(26));
	checkEq(room.spacesNeeded(), 31, "spacesNeeded = stock + 5");
	checkEq(room.minWidth(), 8, "minWidth truncates 8.56 to 8");
	checkEq(room.minHeight(), 8, "minHeight matches minWidth");
}

void testLazyGeneration() {
	const int64_t seed = 0xC0FFEE;

	int probeA = 0;
	{
		Seeded s(seed);
		ExposedShopRoom room;
		(void)room.spacesNeeded();
		probeA = Random::Int(1000);
	}

	int probeB = 0;
	{
		Seeded s(seed);
		ExposedShopRoom room;
		(void)room.spacesNeeded();
		(void)room.spacesNeeded();  // cached: must draw nothing
		probeB = Random::Int(1000);
	}

	checkEq(probeB, probeA, "the second spacesNeeded() does not regenerate");
}

void testPaintEmptyStock() {
	ExposedShopRoom room;
	room.set(1, 1, 8, 8);
	PlainRoom peer;
	peer.set(9, 1, 12, 8);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(8, 4);
	room.connected.put(&peer, door);
	peer.connected.put(&room, door);

	room.setItems({});

	TestLevel level;
	level.makeLevel(20, 20);
	room.paint(level);

	checkEq(level.map[1 + 1 * 20], levels::Terrain::WALL,
	        "paint: perimeter is WALL");
	checkEq(level.map[8 + 8 * 20], levels::Terrain::WALL,
	        "paint: far corner is WALL");
	checkEq(level.map[2 + 2 * 20], levels::Terrain::EMPTY_SP,
	        "paint: interior is EMPTY_SP");
	check(door->type == rooms::Room::Door::Type::REGULAR,
	      "paint: connected door becomes REGULAR");
	check(level.mobs.isEmpty(),
	      "paint: no shopkeeper until Shopkeeper is ported");
	checkEq(level.transitions.size(), 0, "paint: a shop adds no transition");

	check(!room.canPlaceCharacter(Point(3, 3), level),
	      "canPlaceCharacter: nothing may wander into a shop");
}

void testGenerateItemsByDepth() {
	struct Case {
		int depth;
		const char* armor;
	};
	const Case cases[] = {
		{1, kLeatherArmorName},   // default branch
		{6, kLeatherArmorName},   // depth 6
		{11, kMailArmorName},     // depth 11
		{16, kScaleArmorName},    // depth 16
		{20, kPlateArmorName},    // depth 20
		{21, kPlateArmorName},    // depth 21
	};

	for (const Case& c : cases) {
		spdn::Dungeon::depth = c.depth;
		Seeded s(1000 + c.depth);
		const spd::ArrayList<spd::Ref<items::Item>> stock =
			ExposedShopRoom::generate();

		checkEq(stock.size(), 3, "one armour + two rations");
		checkEq(countOf(stock, c.armor), 1, "the depth's armour is stocked");
		checkEq(countOf(stock, kSmallRationName), 2,
		        "two SmallRations are stocked");
		checkEq(nullCount(stock), 0, "no null stock entries");
		checkEq(static_cast<long long>(Random::generatorDepth()), 2,
		        "the shuffle generator is popped again");
	}
	spdn::Dungeon::depth = 0;

	// Same seed, same order (the shuffle is the pushed-generator one).
	spdn::Dungeon::depth = 6;
	std::string first;
	std::string second;
	for (std::string* out : {&first, &second}) {
		Seeded s(777);
		const spd::ArrayList<spd::Ref<items::Item>> stock =
			ExposedShopRoom::generate();
		for (const spd::Ref<items::Item>& item : stock) {
			*out += item->javaClassName();
			*out += ';';
		}
	}
	spdn::Dungeon::depth = 0;
	check(first == second, "the stock order is deterministic for a seed");
}

void testRegistryAndBundle() {
	spd::Bundlable* const inst =
		spd::newInstance(special::ShopRoom::JAVA_CLASS_NAME);
	check(inst != nullptr, "ShopRoom is registered");
	if (inst != nullptr) {
		check(std::strcmp(inst->javaClassName(),
		                  special::ShopRoom::JAVA_CLASS_NAME) == 0,
		      "registry identity is the Java name");
		delete inst;
	}

	special::ShopRoom room;
	room.set(2, 3, 9, 10);

	spd::Bundle bundle;
	bundle.putBundlable("room", &room);
	std::unique_ptr<spd::Bundlable> restored(bundle.get("room"));
	check(restored != nullptr, "registry restores ShopRoom");
	if (restored != nullptr) {
		const special::ShopRoom& r =
			static_cast<const special::ShopRoom&>(*restored);
		checkEq(r.left, 2, "bundle round-trip left");
		checkEq(r.top, 3, "bundle round-trip top");
		checkEq(r.right, 9, "bundle round-trip right");
		checkEq(r.bottom, 10, "bundle round-trip bottom");
	}

	// The entrance Door round-trips through SpecialRoom's save keys.
	special::ShopRoom withDoor;
	withDoor.set(1, 2, 6, 7);
	PlainRoom peer;
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(3, 4);
	door->set(rooms::Room::Door::Type::REGULAR);
	withDoor.connected.put(&peer, door);

	spd::Bundle doorBundle;
	withDoor.storeInBundle(doorBundle);
	check(doorBundle.contains("entrance"), "entrance Door is stored");

	special::ShopRoom restoredDoor;
	restoredDoor.restoreFromBundle(doorBundle);
	check(restoredDoor.entrance() != nullptr, "entrance Door is restored");
	if (restoredDoor.entrance() != nullptr) {
		checkEq(restoredDoor.entrance()->x, 3, "entrance x");
		checkEq(restoredDoor.entrance()->y, 4, "entrance y");
		check(restoredDoor.entrance()->type ==
		          rooms::Room::Door::Type::REGULAR,
		      "entrance type");
	}
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	const int32_t oldDepth = spdn::Dungeon::depth;

	testIdentity();
	testSizeFormula();
	testLazyGeneration();
	testPaintEmptyStock();
	testGenerateItemsByDepth();
	testRegistryAndBundle();

	spdn::Dungeon::depth = oldDepth;

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
