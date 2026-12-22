// Headless test for HallsBossLevel, LastLevel and DeadEndLevel.
//
// WHAT THIS PINS
//   * construction/identity: the Java class names, constructor colours and the
//     min(4, viewDistance) clamp of HallsBossLevel/LastLevel (DeadEndLevel has
//     no clamp);
//   * HallsBossLevel::build(): 32x32 geometry, the entrance + widened exit
//     transitions, ENTRANCE on the entrance cell, EMPTY_SP in the central
//     room, and a reachable entrance -> exit path (the return value of build);
//   * LastLevel::build(): 16x64 geometry, CHASM fill, the central corridor,
//     the entrance room, the single entrance transition (left--/right++/
//     bottom += 2) and AMULET_POS = 12*WIDTH + MID;
//   * LastLevel::buildFlagMaps()/cleanWalls()/updateCellFlags(): the lower
//     strip below the entrance is solid/non-passable, and its discoverable/
//     visited flags follow Java's x-range rule;
//   * DeadEndLevel::build(): the 7x7 box, the water ring, entrance 38, and the
//     branch-dependent transition (REGULAR_ENTRANCE on branch 0, a
//     BRANCH_ENTRANCE with destDepth/destBranch/destType on branch 1);
//   * HallsBossLevel::seal()/unseal(): with `locked` pre-set so Level's loud
//     seal/unseal stubs are no-ops, seal() flips the entrance tile, sets the
//     boss-badge flag and spawns Yog-Dzewa at exit()+3*width; unseal() restores
//     ENTRANCE/EXIT;
//   * Bundle round-trips through the class registry for all three levels
//     (map/size/feeling/locked/transitions);
//   * tileName()/tileDesc(): HallsBossLevel and LastLevel use the HallsLevel
//     message chain exactly like HallsLevel, DeadEndLevel keeps Level's.
//
// FATAL PATHS (documented, not run): HallsBossLevel::activateTransition() with
// the Amulet refuses loudly (WndOptions/AscensionChallenge unported), and
// LastLevel::createItems() is loud until Amulet resolves and Level::drop()
// lands. Both abort the process.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_string.h"

#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/DeadEndLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/LastLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace features = levels::features;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

constexpr const char* kHallsBossName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel";
constexpr const char* kLastName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel";
constexpr const char* kDeadEndName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel";
constexpr const char* kYogDzewaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Saves and installs the Dungeon statics a level build reads, then restores
// them. The observe hook is cleared too (seal/unseal call Dungeon.observe()).
struct WorldState {
	spd::Ref<levels::Level> level = spdn::Dungeon::level;
	int32_t depth = spdn::Dungeon::depth;
	int32_t branch = spdn::Dungeon::branch;
	int32_t challenges = spdn::Dungeon::challenges;
	int64_t seed = spdn::Dungeon::seed;
	bool bossBadge = spdn::Statistics::qualifiedForBossChallengeBadge;

	WorldState() {
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 25;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::challenges = 0;
		spdn::Dungeon::seed = 0x5EED;
	}

	~WorldState() {
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::level = level;
		spdn::Dungeon::depth = depth;
		spdn::Dungeon::branch = branch;
		spdn::Dungeon::challenges = challenges;
		spdn::Dungeon::seed = seed;
		spdn::Statistics::qualifiedForBossChallengeBadge = bossBadge;
	}
};

void noopObserve() {}

// HallsBossLevel::build() can fail (the path check) just like Java; retry a
// few seeds until one builds, as RegularLevel::create() would.
spd::Ref<levels::HallsBossLevel> buildHallsBoss(int64_t seed) {
	for (int attempt = 0; attempt < 200; ++attempt) {
		Random::pushGenerator(seed + attempt);
		spd::Ref<levels::HallsBossLevel> level =
			spd::makeRef<levels::HallsBossLevel>();
		const bool built = level->build();
		Random::popGenerator();
		if (built) return level;
	}
	return nullptr;
}

spd::Ref<levels::LastLevel> buildLast(int64_t seed) {
	Random::pushGenerator(seed);
	spd::Ref<levels::LastLevel> level = spd::makeRef<levels::LastLevel>();
	const bool built = level->build();
	Random::popGenerator();
	check(built, "LastLevel::build returns true");
	return level;
}

void testCreation() {
	WorldState world;

	levels::HallsBossLevel hallsBoss;
	check(std::strcmp(hallsBoss.javaClassName(), kHallsBossName) == 0,
	      "HallsBossLevel javaClassName is the Java name");
	check(hallsBoss.color1 == 0x801500, "HallsBossLevel color1 is the halls red");
	check(hallsBoss.color2 == 0xa68521, "HallsBossLevel color2 is the halls gold");
	check(hallsBoss.viewDistance == 4, "HallsBossLevel clamps viewDistance to 4");
	check(std::strcmp(hallsBoss.tilesTex(), Assets::Environment::TILES_HALLS) == 0,
	      "HallsBossLevel tilesTex matches Java");
	check(std::strcmp(hallsBoss.waterTex(), Assets::Environment::WATER_HALLS) == 0,
	      "HallsBossLevel waterTex matches Java");
	// playLevelMusic() reads the exit tile, so it needs a built level (Java
	// only calls it from GameScene once the level exists); covered in
	// testHallsBossBuild() instead.

	levels::LastLevel last;
	check(std::strcmp(last.javaClassName(), kLastName) == 0,
	      "LastLevel javaClassName is the Java name");
	check(last.color1 == 0x801500, "LastLevel color1 is the halls red");
	check(last.color2 == 0xa68521, "LastLevel color2 is the halls gold");
	check(last.viewDistance == 4, "LastLevel clamps viewDistance to 4");
	check(std::strcmp(last.tilesTex(), Assets::Environment::TILES_HALLS) == 0,
	      "LastLevel tilesTex matches Java");
	check(std::strcmp(last.waterTex(), Assets::Environment::WATER_HALLS) == 0,
	      "LastLevel waterTex matches Java");
	check(levels::LastLevel::AMULET_POS == 12 * 16 + 8,
	      "AMULET_POS is 12*WIDTH + MID");
	last.playLevelMusic();  // guarded no-op

	levels::DeadEndLevel deadEnd;
	check(std::strcmp(deadEnd.javaClassName(), kDeadEndName) == 0,
	      "DeadEndLevel javaClassName is the Java name");
	check(deadEnd.color1 == 0x534f3e, "DeadEndLevel color1 is the caves olive");
	check(deadEnd.color2 == 0xb9d661, "DeadEndLevel color2 is the caves green");
	check(std::strcmp(deadEnd.tilesTex(), Assets::Environment::TILES_CAVES) == 0,
	      "DeadEndLevel tilesTex matches Java");
	check(std::strcmp(deadEnd.waterTex(), Assets::Environment::WATER_HALLS) == 0,
	      "DeadEndLevel waterTex matches Java");
}

void testHallsBossBuild() {
	WorldState world;
	spd::Ref<levels::HallsBossLevel> level = buildHallsBoss(0xC0FFEE);
	check(level != nullptr, "HallsBossLevel::build finds a path");
	if (level == nullptr) return;

	check(level->width() == 32 && level->height() == 32,
	      "HallsBossLevel is 32x32");
	check(level->length() == 32 * 32, "HallsBossLevel length is 1024");
	check(level->transitions.size() == 2,
	      "HallsBossLevel has an entrance and an exit transition");

	const spd::Ref<features::LevelTransition> entrance =
		level->getTransition(features::LevelTransition::Type::REGULAR_ENTRANCE);
	const spd::Ref<features::LevelTransition> exit =
		level->getTransition(features::LevelTransition::Type::REGULAR_EXIT);
	check(entrance != nullptr, "HallsBossLevel entrance transition exists");
	check(exit != nullptr, "HallsBossLevel exit transition exists");
	if (entrance == nullptr || exit == nullptr) return;

	check(level->entrance() == entrance->centerCell,
	      "HallsBossLevel entrance() is the entrance transition cell");
	check(level->exit() == exit->centerCell,
	      "HallsBossLevel exit() is the exit transition cell");
	check(level->map[static_cast<size_t>(level->entrance())] ==
	          levels::Terrain::ENTRANCE,
	      "HallsBossLevel entrance cell is ENTRANCE");

	// The exit transition is widened by one cell on each side (:171-173).
	const int32_t exitX = exit->centerCell % level->width();
	check(exit->left == exitX - 1 && exit->right == exitX + 1,
	      "HallsBossLevel exit transition is widened left/right");

	// Central room interior is EMPTY_SP (ROOM_LEFT=12, ROOM_TOP=8; rows 8-9
	// are WALL_DECO, so row 10 is the first interior row).
	check(level->map[static_cast<size_t>(10 * level->width() + 12)] ==
	          levels::Terrain::EMPTY_SP,
	      "HallsBossLevel central room is EMPTY_SP");

	// The passable map was built from Terrain.flags and the entrance is on it.
	check(level->passable[static_cast<size_t>(level->entrance())] != 0,
	      "HallsBossLevel entrance is passable");

	// playLevelMusic() indexes map[exit()], which only exists on a built
	// level (Java calls it from GameScene after build()).
	level->playLevelMusic();
	check(true, "HallsBossLevel playLevelMusic runs on a built level");
}

void testLastBuild() {
	WorldState world;
	spd::Ref<levels::LastLevel> level = buildLast(0x1A57);
	if (level == nullptr) return;

	check(level->width() == 16 && level->height() == 64,
	      "LastLevel is 16x64");
	check(level->length() == 16 * 64, "LastLevel length is 1024");
	check(level->transitions.size() == 1,
	      "LastLevel has only the entrance transition");

	const int32_t entranceCell = (64 - 10) * 16 + 8;
	const spd::Ref<features::LevelTransition> entry =
		level->getTransition(features::LevelTransition::Type::REGULAR_ENTRANCE);
	check(entry != nullptr, "LastLevel entrance transition exists");
	if (entry == nullptr) return;
	check(entry->centerCell == entranceCell,
	      "LastLevel entrance cell is (height-ROOM_TOP)*width + MID");
	check(entry->left == 8 - 1 && entry->right == 8 + 1,
	      "LastLevel entrance transition is widened left/right");
	check(entry->bottom == 54 + 2,
	      "LastLevel entrance transition extends two rows down");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::ENTRANCE,
	      "LastLevel entrance cell is ENTRANCE");
	check(level->map[static_cast<size_t>(entranceCell + level->width())] ==
	          levels::Terrain::ENTRANCE,
	      "LastLevel second entrance row is ENTRANCE");

	check(level->map[0] == levels::Terrain::CHASM,
	      "LastLevel starts as CHASM (Arrays.fill)");
	// Java paints the bottom row WALL first (LastLevel.java build :127), then
	// fills the entrance room over it (:152, rows height-ROOM_TOP+2..height),
	// so the bottom row ends up floor (decorated or not).
	const int32_t bottom = level->map[static_cast<size_t>((64 - 1) * 16 + 8)];
	check(bottom == levels::Terrain::EMPTY ||
	          bottom == levels::Terrain::EMPTY_DECO,
	      "LastLevel bottom row is entrance-room floor");
	check(level->map[static_cast<size_t>(10 * 16 + 8)] ==
	          levels::Terrain::EMPTY,
	      "LastLevel central corridor is EMPTY");
	check(level->feeling == levels::Level::Feeling::NONE,
	      "LastLevel feeling is NONE");
	check(level->viewDistance == 4, "LastLevel build sets viewDistance 4");
}

void testLastFlagMaps() {
	WorldState world;
	spd::Ref<levels::LastLevel> level = buildLast(0x1A57);
	if (level == nullptr) return;

	level->buildFlagMaps();

	const int32_t strip = (64 - 10 + 2) * 16;
	check(strip == 896, "the lower strip starts at row 56");
	check(level->passable[static_cast<size_t>(strip + 1)] == 0,
	      "lower strip is not passable");
	check(level->solid[static_cast<size_t>(strip + 1)] != 0,
	      "lower strip is solid");
	check(level->avoid[static_cast<size_t>(strip + 1)] == 0,
	      "lower strip is not avoid");

	level->cleanWalls();
	check(level->discoverable[static_cast<size_t>(strip + 1)] == 0,
	      "lower strip x<4 is not discoverable");
	check(level->discoverable[static_cast<size_t>(strip + 13)] == 0,
	      "lower strip x>12 is not discoverable");
	check(level->visited[static_cast<size_t>(strip + 4)] != 0,
	      "lower strip interior is force-visited");

	level->updateCellFlags(strip + 1);
	check(level->passable[static_cast<size_t>(strip + 1)] == 0,
	      "updateCellFlags keeps the lower strip non-passable");
	check(level->discoverable[static_cast<size_t>(strip + 1)] == 0,
	      "updateCellFlags keeps x<4 non-discoverable");
	level->updateCellFlags(strip + 4);
	check(level->visited[static_cast<size_t>(strip + 4)] != 0,
	      "updateCellFlags force-visits the lower strip interior");
}

void testDeadEndBuild() {
	WorldState world;
	spdn::Dungeon::branch = 0;

	spd::Ref<levels::DeadEndLevel> level = spd::makeRef<levels::DeadEndLevel>();
	check(level->build(), "DeadEndLevel::build returns true");
	check(level->width() == 7 && level->height() == 7,
	      "DeadEndLevel is 7x7");
	check(level->transitions.size() == 1,
	      "DeadEndLevel has one transition");
	const spd::Ref<features::LevelTransition> t = level->transitions.get(0);
	check(t->type.has_value() &&
	          *t->type == features::LevelTransition::Type::REGULAR_ENTRANCE,
	      "main-branch DeadEndLevel transition is REGULAR_ENTRANCE");
	check(level->map[static_cast<size_t>(38)] == levels::Terrain::ENTRANCE,
	      "DeadEndLevel entrance is cell 38");
	check(level->map[static_cast<size_t>(7 + 1)] == levels::Terrain::WATER,
	      "DeadEndLevel water ring (row 1)");
	check(level->map[static_cast<size_t>(2 * 7 + 2)] == levels::Terrain::EMPTY,
	      "DeadEndLevel interior is EMPTY");
	check(level->randomRespawnCell(nullptr) == 38 - 7,
	      "DeadEndLevel respawn cell is entrance-width");

	spdn::Dungeon::branch = 1;
	spd::Ref<levels::DeadEndLevel> branchLevel =
		spd::makeRef<levels::DeadEndLevel>();
	check(branchLevel->build(), "branch DeadEndLevel::build returns true");
	const spd::Ref<features::LevelTransition> bt =
		branchLevel->transitions.get(0);
	check(bt->type.has_value() &&
	          *bt->type == features::LevelTransition::Type::BRANCH_ENTRANCE,
	      "side-branch DeadEndLevel transition is BRANCH_ENTRANCE");
	check(bt->destDepth == spdn::Dungeon::depth,
	      "branch transition destDepth is Dungeon.depth");
	check(bt->destBranch == 0, "branch transition destBranch is 0");
	check(bt->destType.has_value() &&
	          *bt->destType == features::LevelTransition::Type::BRANCH_EXIT,
	      "branch transition destType is BRANCH_EXIT");
}

void testSealUnseal() {
	WorldState world;
	spdn::Dungeon::setObserveHookForTest(&noopObserve);

	spd::Ref<levels::HallsBossLevel> level = buildHallsBoss(0xC0FFEE);
	check(level != nullptr, "HallsBossLevel for seal/unseal builds");
	if (level == nullptr) return;
	spdn::Dungeon::level = level;

	// Level::seal()/unseal() are loud stubs while they would touch the hero;
	// pre-set `locked` so their no-op branches run, exactly as the header
	// documents.
	level->locked = true;
	level->seal();

	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "seal sets qualifiedForBossChallengeBadge");
	check(level->map[static_cast<size_t>(level->entrance())] ==
	          levels::Terrain::EMPTY_SP,
	      "seal turns the entrance into EMPTY_SP");
	check(level->mobs.size() == 1, "seal spawns exactly one mob");
	if (level->mobs.size() == 1) {
		const spd::Ref<spdn::actors::mobs::Mob> boss =
			level->mobs.vec().front();
		check(std::strcmp(boss->javaClassName(), kYogDzewaName) == 0,
		      "seal spawns Yog-Dzewa");
		check(boss->pos == level->exit() + level->width() * 3,
		      "Yog-Dzewa spawns at exit()+3*width");
		spdn::actors::Actor::remove(boss);
		level->mobs.clear();
	}

	// Level::unseal() is loud while locked; clear it first (see header).
	level->locked = false;
	level->unseal();
	check(level->map[static_cast<size_t>(level->entrance())] ==
	          levels::Terrain::ENTRANCE,
	      "unseal restores the entrance tile");
	check(level->map[static_cast<size_t>(level->exit())] ==
	          levels::Terrain::EXIT,
	      "unseal turns the exit into EXIT");
}

// The guarded createItems() still replays Java's
// Random.pushGenerator(Random.Long()) bracket: exactly one Long is drawn from
// the main generator, and the Bones payload (skipped) cannot advance it.
void testGuardedCreateItemsRng() {
	levels::HallsBossLevel hallsBoss;

	Random::pushGenerator(0x1234);
	hallsBoss.createItems();
	const int32_t probe = Random::Int(1000);
	Random::popGenerator();

	Random::pushGenerator(0x1234);
	Random::Long();
	const int32_t want = Random::Int(1000);
	Random::popGenerator();

	check(probe == want,
	      "guarded createItems consumes exactly one Long from the main "
	      "generator");

	levels::DeadEndLevel deadEnd;
	Random::pushGenerator(0x4321);
	deadEnd.createItems();
	const int32_t deadProbe = Random::Int(1000);
	Random::popGenerator();

	Random::pushGenerator(0x4321);
	Random::Long();
	const int32_t deadWant = Random::Int(1000);
	Random::popGenerator();

	check(deadProbe == deadWant,
	      "DeadEndLevel guarded createItems consumes exactly one Long");
}

// Builds, stores through Bundle.putBundlable and restores via the class
// registry (the same path test_city_halls_level uses).
template <class LevelT>
std::unique_ptr<LevelT> roundTripBundle(LevelT& source) {
	spd::Bundle bundle;
	bundle.putBundlable("level", &source);
	std::unique_ptr<spd::Bundlable> restored(bundle.get("level"));
	check(restored != nullptr, "the registry restores the level");
	if (restored == nullptr) return nullptr;
	return std::unique_ptr<LevelT>(static_cast<LevelT*>(restored.release()));
}

void testHallsBossBundle() {
	WorldState world;
	spd::Ref<levels::HallsBossLevel> level = buildHallsBoss(0xC0FFEE);
	check(level != nullptr, "HallsBossLevel for bundle builds");
	if (level == nullptr) return;

	level->locked = true;
	level->feeling = levels::Level::Feeling::WATER;

	const std::unique_ptr<levels::HallsBossLevel> restored =
		roundTripBundle(*level);
	check(restored != nullptr, "HallsBossLevel round-trips");
	if (restored == nullptr) return;

	check(restored->width() == level->width() &&
	          restored->height() == level->height(),
	      "HallsBossLevel bundle round-trips size");
	check(restored->map == level->map, "HallsBossLevel bundle round-trips map");
	check(restored->locked, "HallsBossLevel bundle round-trips locked");
	check(restored->feeling == levels::Level::Feeling::WATER,
	      "HallsBossLevel bundle round-trips feeling");
	check(restored->transitions.size() == level->transitions.size(),
	      "HallsBossLevel bundle round-trips transitions");
	const spd::Ref<features::LevelTransition> a =
		level->getTransition(features::LevelTransition::Type::REGULAR_EXIT);
	const spd::Ref<features::LevelTransition> b =
		restored->getTransition(features::LevelTransition::Type::REGULAR_EXIT);
	check(a != nullptr && b != nullptr && a->left == b->left &&
	          a->right == b->right && a->top == b->top &&
	          a->bottom == b->bottom,
	      "HallsBossLevel bundle round-trips the exit rect");
}

void testLastBundle() {
	WorldState world;
	spd::Ref<levels::LastLevel> level = buildLast(0x1A57);
	if (level == nullptr) return;

	const std::unique_ptr<levels::LastLevel> restored =
		roundTripBundle(*level);
	check(restored != nullptr, "LastLevel round-trips");
	if (restored == nullptr) return;

	check(restored->width() == 16 && restored->height() == 64,
	      "LastLevel bundle round-trips size");
	check(restored->map == level->map, "LastLevel bundle round-trips map");
	check(restored->transitions.size() == 1,
	      "LastLevel bundle round-trips the transition");
	const spd::Ref<features::LevelTransition> entry = restored->transitions.get(0);
	check(entry->type.has_value() &&
	          *entry->type ==
	              features::LevelTransition::Type::REGULAR_ENTRANCE,
	      "LastLevel bundle round-trips the entrance type");
	check(entry->left == 7 && entry->right == 9 && entry->bottom == 56,
	      "LastLevel bundle round-trips the entrance rect");
}

void testDeadEndBundle() {
	WorldState world;
	spdn::Dungeon::branch = 1;
	spd::Ref<levels::DeadEndLevel> level = spd::makeRef<levels::DeadEndLevel>();
	level->build();

	const std::unique_ptr<levels::DeadEndLevel> restored =
		roundTripBundle(*level);
	check(restored != nullptr, "DeadEndLevel round-trips");
	if (restored == nullptr) return;

	check(restored->width() == 7 && restored->height() == 7,
	      "DeadEndLevel bundle round-trips size");
	check(restored->map == level->map, "DeadEndLevel bundle round-trips map");
	check(restored->transitions.size() == 1,
	      "DeadEndLevel bundle round-trips the transition");
	const spd::Ref<features::LevelTransition> t = restored->transitions.get(0);
	check(t->type.has_value() &&
	          *t->type == features::LevelTransition::Type::BRANCH_ENTRANCE,
	      "DeadEndLevel bundle round-trips the branch entrance");
	check(t->destDepth == spdn::Dungeon::depth && t->destBranch == 0,
	      "DeadEndLevel bundle round-trips the destination depth/branch");
	check(t->destType.has_value() &&
	          *t->destType == features::LevelTransition::Type::BRANCH_EXIT,
	      "DeadEndLevel bundle round-trips the destination type");
}

void testTileText() {
	WorldState world;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	levels::HallsLevel halls;
	levels::HallsBossLevel hallsBoss;

	const spd::String waterName = hallsBoss.tileName(levels::Terrain::WATER);
	check(waterName == halls.tileName(levels::Terrain::WATER),
	      "HallsBossLevel WATER name is the HallsLevel bundle entry");
	check(waterName.str() != noText,
	      "HallsBossLevel WATER name finds the bundle");
	check(!(waterName ==
	        hallsBoss.Level::tileName(levels::Terrain::WATER)),
	      "HallsBossLevel tileName(WATER) overrides Level");

	const spd::String statueName = hallsBoss.tileName(levels::Terrain::STATUE);
	check(statueName == hallsBoss.tileName(levels::Terrain::STATUE_SP),
	      "HallsBossLevel STATUE and STATUE_SP share one name");
	check(statueName == halls.tileName(levels::Terrain::STATUE),
	      "HallsBossLevel STATUE name is the HallsLevel bundle entry");

	const spd::String decoName =
		hallsBoss.tileName(levels::Terrain::REGION_DECO);
	check(decoName == hallsBoss.tileName(levels::Terrain::REGION_DECO_ALT),
	      "HallsBossLevel region decorations share one name");
	check(decoName == halls.tileName(levels::Terrain::REGION_DECO),
	      "HallsBossLevel region deco name is the HallsLevel bundle entry");

	check(hallsBoss.tileName(levels::Terrain::EMPTY) ==
	          hallsBoss.Level::tileName(levels::Terrain::EMPTY),
	      "HallsBossLevel tileName falls back to Level");

	const spd::String bookshelfDesc =
		hallsBoss.tileDesc(levels::Terrain::BOOKSHELF);
	check(bookshelfDesc == halls.tileDesc(levels::Terrain::BOOKSHELF),
	      "HallsBossLevel BOOKSHELF desc is the HallsLevel bundle entry");
	check(bookshelfDesc.str() != noText,
	      "HallsBossLevel BOOKSHELF desc finds the bundle");

	levels::LastLevel last;
	const spd::String lastWaterName = last.tileName(levels::Terrain::WATER);
	check(lastWaterName == halls.tileName(levels::Terrain::WATER),
	      "LastLevel WATER name is the HallsLevel bundle entry");
	check(!(lastWaterName ==
	        last.Level::tileName(levels::Terrain::WATER)),
	      "LastLevel tileName(WATER) overrides Level");
	check(last.tileDesc(levels::Terrain::WATER) ==
	          halls.tileDesc(levels::Terrain::WATER),
	      "LastLevel WATER desc is the HallsLevel bundle entry");

	levels::DeadEndLevel deadEnd;
	check(deadEnd.tileName(levels::Terrain::WATER) ==
	          deadEnd.Level::tileName(levels::Terrain::WATER),
	      "DeadEndLevel keeps Level's tileName");
	const spd::String deadWaterDesc =
		deadEnd.tileDesc(levels::Terrain::WATER);
	check(deadWaterDesc == deadEnd.Level::tileDesc(levels::Terrain::WATER),
	      "DeadEndLevel keeps Level's tileDesc");
	check(deadWaterDesc.str() != noText,
	      "DeadEndLevel WATER desc finds the Level bundle");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	// createItems() reads Bones through FileUtils: point the save layer at the
	// HAL stub's scratch root (no bones.dat there, so Bones.get() is null).
	hal_stub_files_reset("spd_test_halls_last_levels");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));

	testCreation();
	testHallsBossBuild();
	testLastBuild();
	testLastFlagMaps();
	testDeadEndBuild();
	testSealUnseal();
	testGuardedCreateItemsRng();
	testHallsBossBundle();
	testLastBundle();
	testDeadEndBundle();
	testTileText();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_halls_last_levels: all %d checks passed\n", g_checks);
	return 0;
}
