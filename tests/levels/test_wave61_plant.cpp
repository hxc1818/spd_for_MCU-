// SPD-MCU -- Wave 61 lane B test for Level::plant and its call sites.
//
// WHAT THIS PINS
//   1. Level::plant(Seed, pos) (Level.java:1057-1093): the grass rewrite for
//      the whitelisted terrains (EMPTY / HIGH_GRASS / ... -> GRASS) through
//      Level::set (so the cell flags follow), the plant stored in
//      level.plants, the returned Ref being exactly the stored plant, and a
//      non-whitelisted terrain (WATER) left alone while the plant is still
//      placed;
//   2. a pre-existing plant is withered (uprooted) before the new one is
//      stored at the same cell;
//   3. the NO_HERBALISM early return: the grass rewrite still happens (Java's
//      "RNG implications in levelgen" comment), null is returned and nothing
//      is stored;
//   4. SecretGardenRoom::paint() plants its four seeds through Level::plant
//      and lights the Foliage blob;
//   5. SecretLarderRoom::paint() plants the Blandfruit bush through
//      Level::plant, on the grass centre of its water pool, and drops the
//      food;
//   6. WandOfRegrowth::plantSeed() is the thin Level::plant wrapper the
//      regrowth wand's zap uses.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretGardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLarderRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace secret = rooms::secret;
namespace actors = spdn::actors;
namespace plants = spdn::plants;
namespace items = spdn::items;
namespace wands = items::wands;
namespace watabou = spd::game::com::watabou::utils;

constexpr const char* kDewcatcher =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher";
constexpr const char* kSeedpod =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod";
constexpr const char* kStarflower =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower";
constexpr const char* kBlandfruitBush =
	"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush";
constexpr const char* kFoliage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got == nullptr ? "(null)" : got, want);
		++g_failures;
	}
}

// RAII seed: reset to one pushed generator, pop on exit (the shop-room test's
// convention).
struct Seeded {
	explicit Seeded(int64_t seed) {
		watabou::Random::resetGenerators();
		watabou::Random::pushGenerator(seed);
	}
	~Seeded() { watabou::Random::popGenerator(); }
	Seeded(const Seeded&) = delete;
	Seeded& operator=(const Seeded&) = delete;
};

// The smallest concrete Level: Level is abstract in Java too.
class PlantTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.levels.PlantTestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Minimal concrete Room, used as the other end of a secret room's door.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.spdtest.levels.PlantPlainRoom";
	}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::depth = 0;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	watabou::Random::resetGenerators();
}

spd::Ref<PlantTestLevel> makeOpenLevel(int w, int h) {
	const spd::Ref<PlantTestLevel> level = spd::makeRef<PlantTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

int cell(int x, int y) { return x + y * 9; }

// ---------------------------------------------------------------------------
// Level::plant itself
// ---------------------------------------------------------------------------

void testPlantSeed() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);

	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::EMPTY,
	        "cell starts EMPTY");

	spd::Ref<plants::Plant> grown;
	{
		Seeded s(0x6110001);
		const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
		grown = level->plant(*seed, pos);
	}

	check(grown != nullptr, "plant returns the new plant");
	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "EMPTY is rewritten to GRASS");
	checkEq(level->plants.size, 1, "one plant is registered");
	check(level->plants.get(pos) == grown, "the registered plant is the return");
	if (grown != nullptr) {
		checkStr(grown->javaClassName(), kDewcatcher,
		         "the plant is the seed's plant");
		checkEq(grown->pos, pos, "the plant knows its cell");
	}
	// Level::set ran updateCellFlags: GRASS is passable.
	check(level->passable[static_cast<size_t>(pos)] != 0,
	      "GRASS is passable after the rewrite");

	// HIGH_GRASS is also in the whitelist.
	const int high = cell(2, 2);
	levels::Level::set(high, levels::Terrain::HIGH_GRASS, level.get());
	{
		Seeded s(0x6110002);
		const spd::Ref<wands::WandOfRegrowth::Seedpod::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Seedpod::Seed>();
		level->plant(*seed, high);
	}
	checkEq(level->map[static_cast<size_t>(high)], levels::Terrain::GRASS,
	        "HIGH_GRASS is rewritten to GRASS");

	// WATER is not whitelisted: the map keeps it, the plant still lands.
	const int water = cell(6, 6);
	levels::Level::set(water, levels::Terrain::WATER, level.get());
	{
		Seeded s(0x6110003);
		const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
		level->plant(*seed, water);
	}
	checkEq(level->map[static_cast<size_t>(water)], levels::Terrain::WATER,
	        "WATER is not rewritten");
	check(level->plants.get(water) != nullptr, "a plant still lands on water");
	checkEq(level->plants.size, 3, "three plants are registered");
}

void testExistingPlantWithers() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);

	spd::Ref<plants::Plant> first;
	{
		Seeded s(0x6110010);
		const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
		first = level->plant(*seed, pos);
	}
	check(first != nullptr, "the first plant is placed");

	spd::Ref<plants::Plant> second;
	{
		Seeded s(0x6110011);
		const spd::Ref<wands::WandOfRegrowth::Seedpod::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Seedpod::Seed>();
		second = level->plant(*seed, pos);
	}
	check(second != nullptr, "the second plant is placed");
	check(second != first, "the second plant replaces the first");
	check(level->plants.get(pos) == second, "the level holds the second");
	checkEq(level->plants.size, 1, "still one plant at the cell");
	checkStr(second->javaClassName(), kSeedpod, "the second is a Seedpod");
}

void testNoHerbalism() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	spdn::Dungeon::challenges = spdn::Challenges::NO_HERBALISM;
	const int pos = cell(4, 4);

	spd::Ref<plants::Plant> grown;
	{
		Seeded s(0x6110020);
		const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
		grown = level->plant(*seed, pos);
	}
	spdn::Dungeon::challenges = 0;

	check(grown == nullptr, "NO_HERBALISM returns null");
	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "the grass rewrite happens before the early return");
	check(level->plants.get(pos) == nullptr, "no plant is stored");
	checkEq(level->plants.size, 0, "the plants map stays empty");
}

// ---------------------------------------------------------------------------
// The secret rooms
// ---------------------------------------------------------------------------

// One room of the given bounds connected to a peer through `door`.
void connect(rooms::Room& room, rooms::Room& peer,
             const spd::Ref<rooms::Room::Door>& door) {
	room.connected.put(&peer, door);
	peer.connected.put(&room, door);
}

void testGardenRoom() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = spd::makeRef<PlantTestLevel>();
	level->setSize(13, 13);
	spdn::Dungeon::level = level;

	secret::SecretGardenRoom room;
	room.set(1, 1, 10, 10);
	PlainRoom peer;
	peer.set(11, 1, 12, 10);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(10, 5);
	connect(room, peer, door);

	{
		Seeded s(0x6110030);
		room.paint(*level);
	}

	checkEq(level->plants.size, 4, "the garden plants four seeds");
	int starflowers = 0;
	int seedpods = 0;
	int dewcatchers = 0;
	for (const spd::Ref<plants::Plant>& p : level->plants.valueList()) {
		check(p != nullptr, "every garden plant is stored");
		if (p == nullptr) continue;
		if (std::strcmp(p->javaClassName(), kStarflower) == 0) starflowers++;
		if (std::strcmp(p->javaClassName(), kSeedpod) == 0) seedpods++;
		if (std::strcmp(p->javaClassName(), kDewcatcher) == 0) dewcatchers++;
	}
	checkEq(starflowers, 1, "one Starflower");
	checkEq(seedpods + dewcatchers, 3, "the three wand plants");
	check(seedpods >= 1, "at least one Seedpod");
	check(dewcatchers >= 1, "at least one Dewcatcher");

	check(door->type == rooms::Room::Door::Type::HIDDEN,
	      "the garden entrance becomes HIDDEN");
	checkEq(level->map[static_cast<size_t>(1 + 1 * 13)], levels::Terrain::WALL,
	        "the garden ring is WALL");
	const int inner = level->map[static_cast<size_t>(5 + 5 * 13)];
	check(inner == levels::Terrain::GRASS ||
	          inner == levels::Terrain::HIGH_GRASS,
	      "the garden floor is grass");

	const spd::Class* const foliage = spd::findClass(kFoliage);
	check(foliage != nullptr, "Foliage is registered");
	if (foliage != nullptr) {
		const spd::Ref<actors::blobs::Blob> light = level->blobs.get(foliage);
		check(light != nullptr, "the garden seeds a Foliage blob");
		if (light != nullptr) {
			checkEq(light->volume, 64, "Foliage covers the 8x8 interior");
		}
	}
}

void testLarderRoom() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = spd::makeRef<PlantTestLevel>();
	level->setSize(13, 13);
	spdn::Dungeon::level = level;
	spdn::Dungeon::depth = 0;

	secret::SecretLarderRoom room;
	room.set(1, 1, 9, 9);
	PlainRoom peer;
	peer.set(10, 1, 12, 9);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(9, 5);
	connect(room, peer, door);

	const spd::game::com::watabou::utils::Point c = room.center();

	{
		Seeded s(0x6110040);
		room.paint(*level);
	}

	const int centre = 5 + 5 * 13;
	checkEq(c.x, 5, "the 9x9 room centre is x=5");
	checkEq(c.y, 5, "the 9x9 room centre is y=5");
	checkEq(level->map[static_cast<size_t>(level->pointToCell(c))],
	        levels::Terrain::GRASS, "the pool centre is GRASS");
	checkEq(level->map[static_cast<size_t>(5 + 4 * 13)],
	        levels::Terrain::WATER, "the pool around it is WATER");

	checkEq(level->plants.size, 1, "the larder plants one bush");
	const spd::Ref<plants::Plant> bush =
		level->plants.get(level->pointToCell(c));
	check(bush != nullptr, "the bush is at the centre");
	if (bush != nullptr) {
		checkStr(bush->javaClassName(), kBlandfruitBush,
		         "the plant is a BlandfruitBush");
	}
	checkEq(level->map[static_cast<size_t>(centre)], levels::Terrain::GRASS,
	        "the centre stays GRASS");

	check(door->type == rooms::Room::Door::Type::HIDDEN,
	      "the larder entrance becomes HIDDEN");
	// Depth 0: extra food = 150 * 1 = one ChargrilledMeat.
	checkEq(level->heaps.size, 1, "one food heap is dropped");
}

// ---------------------------------------------------------------------------
// The regrowth wand
// ---------------------------------------------------------------------------

class RegrowthProbe : public wands::WandOfRegrowth {
public:
	using wands::WandOfRegrowth::plantSeed;
};

void testWandPlantSeed() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(2, 2);
	levels::Level::set(pos, levels::Terrain::HIGH_GRASS, level.get());

	RegrowthProbe probe;
	{
		Seeded s(0x6110050);
		const spd::Ref<wands::WandOfRegrowth::Seedpod::Seed> seed =
			spd::makeRef<wands::WandOfRegrowth::Seedpod::Seed>();
		probe.plantSeed(pos, *seed);
	}

	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "the wand's plantSeed rewrites high grass");
	check(level->plants.get(pos) != nullptr, "the wand's seed is planted");
	checkStr(level->plants.get(pos)->javaClassName(), kSeedpod,
	         "the wand planted a Seedpod");
}

}  // namespace

int main() {
	testPlantSeed();
	testExistingPlantWithers();
	testNoHerbalism();
	testGardenRoom();
	testLarderRoom();
	testWandPlantSeed();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave61_plant: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave61_plant: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
