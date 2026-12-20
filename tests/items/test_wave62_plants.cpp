// SPD-MCU -- Wave 62 lane A test for the completed plant family.
//
// WHAT THIS PINS
//   1. Plant.Seed.onThrow (Plant.java:153-175): a seed thrown on plain ground
//      is planted through Level::plant (terrain rewritten to GRASS, the plant
//      stored at the cell); the Warden subclass furrows the surrounding bare
//      cells; the ALCHEMY and NO_HERBALISM fallbacks drop the seed as a heap.
//   2. Plant.trigger on the hero (Plant.java:60-80): the hero is interrupted,
//      the concrete activate() runs on it, the plant is withered (uprooted)
//      and the Bestiary records the plant class.
//   3. Level.pressCell's plant branch (Level.java:1296-1310): a plant on the
//      pressed cell is triggered.
//   4. GardenRoom.paint() (GardenRoom.java:36-65) planting its bushes through
//      Level::plant and lighting the Foliage blob.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/GardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace special = rooms::special;
namespace actors = spdn::actors;
namespace hero = actors::hero;
namespace plants = spdn::plants;
namespace journal = spdn::journal;
namespace watabou = spd::game::com::watabou::utils;

constexpr const char* kSungrass =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass";
constexpr const char* kSungrassHealth =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health";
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

// RAII seed: reset to one pushed generator, pop on exit (the wave61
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

// Dungeon.hero as a Char (the provider a live run installs).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract in Java too.
class PlantTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.levels.Wave62PlantLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

	// itemsToSpawn is protected in Level; the garden's IronKey lands there.
	int spawnCount() const {
		return static_cast<int>(itemsToSpawn.size());
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Minimal concrete Room, used as the other end of the garden's door.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.spdtest.levels.Wave62PlainRoom";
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

// 9x9 helper cell.
int cell(int x, int y) { return x + y * 9; }

// ---------------------------------------------------------------------------
// 1. Seed::onThrow
// ---------------------------------------------------------------------------

void testSeedThrow() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;

	// Plain ground: the seed is planted through Level::plant.
	const int pos = cell(4, 4);
	{
		const spd::Ref<plants::Sungrass::Seed> seed =
			spd::makeRef<plants::Sungrass::Seed>();
		seed->onThrow(pos);
	}
	const spd::Ref<plants::Plant> grown = level->plants.get(pos);
	check(grown != nullptr, "onThrow plants the seed on plain ground");
	if (grown != nullptr) {
		checkStr(grown->javaClassName(), kSungrass,
		         "the planted plant is the seed's plant");
		checkEq(grown->pos, pos, "the plant knows its cell");
	}
	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "the throw rewrites EMPTY to GRASS");

	// Warden: the surrounding bare cells are furrowed.
	theHero->subClass = hero::HeroSubClass::WARDEN;
	const int pos2 = cell(2, 2);
	{
		const spd::Ref<plants::Sungrass::Seed> seed =
			spd::makeRef<plants::Sungrass::Seed>();
		seed->onThrow(pos2);
	}
	checkEq(level->map[static_cast<size_t>(pos2 + 1)],
	        levels::Terrain::FURROWED_GRASS,
	        "the Warden furrows the right neighbour");
	checkEq(level->map[static_cast<size_t>(pos2 + 9)],
	        levels::Terrain::FURROWED_GRASS,
	        "the Warden furrows the cell below");
	theHero->subClass = hero::HeroSubClass::NONE;

	// ALCHEMY: Java falls back to Item.onThrow (a heap drop).
	const int heapsBefore = level->heaps.size;
	const int alchemy = cell(6, 6);
	levels::Level::set(alchemy, levels::Terrain::ALCHEMY, level.get());
	{
		const spd::Ref<plants::Sungrass::Seed> seed =
			spd::makeRef<plants::Sungrass::Seed>();
		seed->onThrow(alchemy);
	}
	check(level->plants.get(alchemy) == nullptr,
	      "no plant on an alchemy cell");
	checkEq(level->heaps.size, heapsBefore + 1,
	        "the alchemy seed is dropped as a heap");

	// NO_HERBALISM: the same fallback.
	spdn::Dungeon::challenges = spdn::Challenges::NO_HERBALISM;
	const int challenged = cell(7, 7);
	{
		const spd::Ref<plants::Sungrass::Seed> seed =
			spd::makeRef<plants::Sungrass::Seed>();
		seed->onThrow(challenged);
	}
	spdn::Dungeon::challenges = 0;
	check(level->plants.get(challenged) == nullptr,
	      "no plant under NO_HERBALISM");
	checkEq(level->heaps.size, heapsBefore + 2,
	        "the challenged seed is dropped as a heap");
}

// ---------------------------------------------------------------------------
// 2. Plant::trigger on the hero
// ---------------------------------------------------------------------------

void testPlantTriggerOnHero() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);

	const int pos = cell(4, 4);
	theHero->pos = pos;
	actors::Actor::add(theHero);
	theHero->resting = true;

	const spd::Ref<plants::Sungrass::Seed> seed =
		spd::makeRef<plants::Sungrass::Seed>();
	const spd::Ref<plants::Plant> plant = level->plant(*seed, pos);
	check(plant != nullptr, "the plant is placed for trigger()");
	check(theHero->resting, "planting alone does not interrupt the hero");
	check(theHero->buff(kSungrassHealth) == nullptr,
	      "no Sungrass buff before the trigger");

	plant->trigger();

	check(!theHero->resting, "trigger interrupts the hero");
	check(level->plants.get(pos) == nullptr,
	      "trigger withers (uproots) the plant");
	check(theHero->buff(kSungrassHealth) != nullptr,
	      "Sungrass activates on the hero");

	const spd::Class* const sungrass = spd::findClass(kSungrass);
	check(sungrass != nullptr, "Sungrass is in the class registry");
	if (sungrass != nullptr) {
		check(journal::Bestiary::isSeen(sungrass),
		      "the Bestiary marks the plant seen");
		checkEq(journal::Bestiary::encounterCount(sungrass), 1,
		        "the Bestiary counts one encounter");
	}
}

// ---------------------------------------------------------------------------
// 3. Level::pressCell's plant branch
// ---------------------------------------------------------------------------

void testPressCellPlant() {
	resetWorld();
	const spd::Ref<PlantTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	theHero->pos = cell(1, 1);
	actors::Actor::add(theHero);

	const int pos = cell(3, 3);
	const spd::Ref<plants::Sungrass::Seed> seed =
		spd::makeRef<plants::Sungrass::Seed>();
	const spd::Ref<plants::Plant> plant = level->plant(*seed, pos);
	check(plant != nullptr, "the plant is placed for pressCell()");

	level->pressCell(pos);

	check(level->plants.get(pos) == nullptr,
	      "pressCell triggers the plant on the cell");
}

// ---------------------------------------------------------------------------
// 4. GardenRoom through Level::plant
// ---------------------------------------------------------------------------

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
	spdn::Dungeon::depth = 1;

	special::GardenRoom room;
	room.set(1, 1, 10, 10);
	PlainRoom peer;
	peer.set(11, 1, 12, 10);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(10, 5);
	connect(room, peer, door);

	{
		Seeded s(0x6200013);
		room.paint(*level);
	}

	check(door->type == rooms::Room::Door::Type::LOCKED,
	      "the garden entrance becomes LOCKED");
	checkEq(level->spawnCount(), 1, "the garden adds one IronKey");

	// The bush roll places at most one Sungrass and one Blandfruit bush, and
	// every plant goes through Level::plant (grass under it).
	check(level->plants.size <= 2, "the garden plants at most two seeds");
	int sungrass = 0;
	int bushes = 0;
	for (const spd::Ref<plants::Plant>& p : level->plants.valueList()) {
		check(p != nullptr, "every garden plant is stored");
		if (p == nullptr) continue;
		const int pos = p->pos;
		check(pos >= 0 && pos < 13 * 13, "the plant cell is in the level");
		if (std::strcmp(p->javaClassName(), kSungrass) == 0) {
			++sungrass;
		} else if (std::strcmp(p->javaClassName(), kBlandfruitBush) == 0) {
			++bushes;
		} else {
			check(false, "the garden only plants Sungrass or a bush");
		}
		checkEq(level->map[static_cast<size_t>(pos)],
		        levels::Terrain::GRASS,
		        "Level::plant leaves GRASS under the garden plant");
	}
	check(sungrass <= 1, "at most one Sungrass");
	check(bushes <= 1, "at most one Blandfruit bush");
	if (level->plants.size == 2) {
		checkEq(sungrass, 1, "the two-plant roll pairs a Sungrass");
		checkEq(bushes, 1, "the two-plant roll pairs a bush");
	}

	const spd::Class* const foliage = spd::findClass(kFoliage);
	check(foliage != nullptr, "Foliage is registered");
	if (foliage != nullptr) {
		const spd::Ref<actors::blobs::Blob> light = level->blobs.get(foliage);
		check(light != nullptr, "the garden seeds the Foliage light");
		if (light != nullptr) {
			checkEq(light->volume, 64, "Foliage covers the 8x8 interior");
		}
	}
}

}  // namespace

int main() {
	testSeedThrow();
	testPlantTriggerOnHero();
	testPressCellPlant();
	testGardenRoom();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave62_plants: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave62_plants: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
