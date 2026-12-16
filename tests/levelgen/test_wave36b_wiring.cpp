// Wave 36B wiring test: the room-selection tables, the special/secret room
// factories, the Generator exotic tables and Dungeon's seed setup.
//
// No gtest: plain checks, nonzero exit.

#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace special = rooms::special;
namespace secret = rooms::secret;
namespace items = spdn::items;
namespace potions = items::potions;
namespace scrolls = items::scrolls;
namespace trinkets = items::trinkets;
namespace mobs = spdn::actors::mobs;
namespace utils = spdn::utils;
namespace watabou = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

// ---------------------------------------------------- standard room table
void testStandardRoomTable() {
	const int32_t oldDepth = spdn::Dungeon::depth;

	int total = 0;
	for (int depth = 1; depth <= 26; depth++) {
		spdn::Dungeon::depth = depth;
		std::set<std::string> seen;
		for (int i = 0; i < 60; i++) {
			std::unique_ptr<standard::StandardRoom> room(
				standard::StandardRoom::createRoom());
			check(room != nullptr, "createRoom is non-null");
			if (room == nullptr) continue;
			check(std::strncmp(
			              room->javaClassName(),
			              "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
			              "standard.",
			              std::strlen("com.shatteredpixel.shatteredpixeldungeon."
			                          "levels.rooms.standard.")) == 0,
			      "createRoom returns a standard room");
			seen.insert(room->javaClassName());
			total++;
		}
		// Depth 5's Java chance row has only four non-zero entries, so four
		// distinct rooms is the most any depth row guarantees.
		check(seen.size() >= 4,
		      "depth " + std::to_string(depth) + " exercises several rooms");
	}
	check(total == 26 * 60, "every depth row is represented");
	spdn::Dungeon::depth = oldDepth;
}

// -------------------------------------------------- special/secret rooms
void testRoomFactories() {
	static const char* const kSpecials[] = {
		"ArmoryRoom",     "CryptRoom",      "CrystalChoiceRoom",
		"CrystalPathRoom", "CrystalVaultRoom", "GardenRoom",
		"LaboratoryRoom", "LibraryRoom",    "MagicalFireRoom",
		"MagicWellRoom",  "PitRoom",        "PoolRoom",
		"RunestoneRoom",  "SacrificeRoom",  "SentryRoom",
		"StatueRoom",     "StorageRoom",    "ToxicGasRoom",
		"TrapsRoom",      "TreasuryRoom",   "WeakFloorRoom",
	};
	for (const char* name : kSpecials) {
		const std::string full =
			std::string("com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
			            "special.") + name;
		check(special::SpecialRoom::hasRoomFactory(full.c_str()),
		      "special factory " + full);
	}

	static const char* const kSecrets[] = {
		"SecretArtilleryRoom",  "SecretChestChasmRoom", "SecretGardenRoom",
		"SecretHoardRoom",      "SecretHoneypotRoom",   "SecretLaboratoryRoom",
		"SecretLarderRoom",     "SecretLibraryRoom",    "SecretMazeRoom",
		"SecretRunestoneRoom",  "SecretSummoningRoom",  "SecretWellRoom",
	};
	for (const char* name : kSecrets) {
		const std::string full =
			std::string("com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
			            "secret.") + name;
		check(special::SpecialRoom::hasRoomFactory(full.c_str()),
		      "secret factory " + full);
	}
}

// --------------------------------------------------------- exotic tables
void testExoticTables() {
	check(potions::exotic::ExoticPotion::regToExo().size() == 12,
	      "12 potion conversion entries");
	check(scrolls::exotic::ExoticScroll::regToExo().size() == 12,
	      "12 scroll conversion entries");

	check(trinkets::ExoticCrystals::consumableExoticChance(-1) == 0.0f,
	      "no crystals: 0%");
	check(trinkets::ExoticCrystals::consumableExoticChance(0) == 0.2f,
	      "level 0 crystals: 20%");
	check(trinkets::ExoticCrystals::consumableExoticChance(2) == 0.6f,
	      "level 2 crystals: 60%");

	// Every Generator exotic key must exist in one of the two maps, and the
	// values must be the exotic counterpart.
	check(scrolls::exotic::ExoticScroll::exoticFor(
	          "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	          "ScrollOfUpgrade") != nullptr,
	      "Generator's ScrollOfUpgrade key is the real map");
	check(std::strcmp(
	          scrolls::exotic::ExoticScroll::exoticFor(
	              "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	              "ScrollOfUpgrade"),
	          "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	          "ScrollOfEnchantment") == 0,
	      "ScrollOfUpgrade -> ScrollOfEnchantment");
}

// ------------------------------------------------------------ MobSpawner
void testMobSpawnerTable() {
	for (int depth = 1; depth <= 25; depth++) {
		const spd::ArrayList<const spd::Class*> rotation =
			mobs::MobSpawner::getMobRotation(depth);
		check(!rotation.isEmpty(),
		      "mob rotation is non-empty at depth " + std::to_string(depth));
	}
}

// ------------------------------------------------------------- Dungeon
void testDungeonSeeds() {
	const std::string oldCustom = spdn::SPDSettings::customSeed();
	const int64_t oldDaily = spdn::SPDSettings::lastDaily();
	const bool oldDailyFlag = spdn::Dungeon::daily;
	const spd::String oldText = spdn::Dungeon::customSeedText;
	const int64_t oldSeed = spdn::Dungeon::seed;

	spdn::SPDSettings::customSeed("ABCDEFGHI");
	spdn::Dungeon::daily = false;
	spdn::Dungeon::customSeedText = "";
	spdn::Dungeon::initSeed();
	check(spdn::Dungeon::customSeedText == "ABCDEFGHI",
	      "custom seed text is kept");
	check(spdn::Dungeon::seed ==
	          utils::DungeonSeed::convertFromText("ABCDEFGHI"),
	      "custom seed converts to its long");

	spdn::SPDSettings::customSeed("");
	spdn::SPDSettings::lastDaily(0);
	spdn::Dungeon::daily = true;
	spdn::Dungeon::initSeed();
	check(spdn::Dungeon::customSeedText == "1970-01-01",
	      "daily seed text is the UTC date");
	check(spdn::Dungeon::seed == utils::DungeonSeed::TOTAL_SEEDS,
	      "daily seed is offset by TOTAL_SEEDS");

	spdn::SPDSettings::customSeed(oldCustom);
	spdn::SPDSettings::lastDaily(oldDaily);
	spdn::Dungeon::daily = oldDailyFlag;
	spdn::Dungeon::customSeedText = oldText;
	spdn::Dungeon::seed = oldSeed;
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(static_cast<int64_t>(0x5EED));

	testStandardRoomTable();
	testRoomFactories();
	testExoticTables();
	testMobSpawnerTable();
	testDungeonSeeds();

	watabou::Random::popGenerator();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
