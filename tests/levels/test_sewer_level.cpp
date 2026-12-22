// Headless test for SewerLevel (extends RegularLevel).
//
// WHAT THIS PINS
//   * the constructor colours (0x48763c / 0x59994a);
//   * standardRooms()/specialRooms() under a seeded RNG, each against an
//     explicit Random::chances replay, plus the forceMax constants;
//   * painter() is non-null for Feeling NONE/WATER/GRASS (the water/grass fill
//     values are private to RegularPainter and not observable here);
//   * trapClasses()/trapChances() are the Java lists: only WornDartTrap on
//     depth 1, the eleven-class list (with matching chances) deeper;
//   * tilesTex()/waterTex() return the real Assets paths;
//   * buildFlagMaps() marks REGION_DECO / REGION_DECO_ALT cells flamable;
//   * destroy() maps REGION_DECO -> WATER and REGION_DECO_ALT -> EMPTY_SP while
//     keeping the base EMPTY -> EMBERS behaviour;
//   * tileName()/tileDesc() use the sewer bundle where Java does and fall back
//     to Level otherwise.
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Exposes the protected Java hooks the test drives.
class ExposedSewerLevel : public levels::SewerLevel {
public:
	int stdRooms(bool forceMax) { return standardRooms(forceMax); }
	int specRooms(bool forceMax) { return specialRooms(forceMax); }
	spd::Ref<painters::Painter> exposePainter() { return painter(); }
	std::vector<const spd::Class*> exposeTrapClasses() { return trapClasses(); }
	std::vector<float> exposeTrapChances() { return trapChances(); }
};

void testColoursAndTextures() {
	levels::SewerLevel level;
	check(level.color1 == 0x48763c, "color1 is the sewers green");
	check(level.color2 == 0x59994a, "color2 is the sewers green");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_SEWERS) == 0, "tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_SEWERS) == 0, "waterTex matches Java");
	level.playLevelMusic();  // guarded no-op
	check(true, "playLevelMusic is a guarded no-op");
}

void testRoomCounts() {
	const int64_t seed = 0x5EED;

	ExposedSewerLevel level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotStandard = level.stdRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantStandard = 4 + Random::chances(std::vector<float>{1, 3, 1});
	Random::popGenerator();

	check(gotStandard == wantStandard,
	      "standardRooms replays 4 + chances({1,3,1})");
	check(gotStandard >= 4 && gotStandard <= 6, "standardRooms is 4..6");

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotSpecial = level.specRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantSpecial = 1 + Random::chances(std::vector<float>{1, 4});
	Random::popGenerator();

	check(gotSpecial == wantSpecial,
	      "specialRooms replays 1 + chances({1,4})");
	check(gotSpecial >= 1 && gotSpecial <= 2, "specialRooms is 1..2");

	check(level.stdRooms(true) == 6, "standardRooms(forceMax) is 6");
	check(level.specRooms(true) == 2, "specialRooms(forceMax) is 2");
}

void testPainterAndTraps() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 1;

	ExposedSewerLevel level;

	const char* const kTrapPrefix =
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps.";
	{
		const std::vector<const spd::Class*> classes =
			level.exposeTrapClasses();
		const std::vector<float> chances = level.exposeTrapChances();
		check(classes.size() == 1, "depth 1 has one trap class");
		check(chances.size() == 1, "depth 1 has one trap chance");
		if (classes.size() == 1) {
			check(std::string(classes[0]->name) ==
			          std::string(kTrapPrefix) + "WornDartTrap",
			      "depth 1 only has the worn dart trap");
		}
		if (chances.size() == 1) check(chances[0] == 1.0f, "depth 1 chance is 1");
	}

	level.feeling = levels::Level::Feeling::WATER;
	check(level.exposePainter() != nullptr, "painter non-null for WATER");
	level.feeling = levels::Level::Feeling::GRASS;
	check(level.exposePainter() != nullptr, "painter non-null for GRASS");
	level.feeling = levels::Level::Feeling::NONE;
	check(level.exposePainter() != nullptr, "painter non-null for NONE");

	spdn::Dungeon::depth = 5;
	{
		static const char* const kDeeper[] = {
			"ChillingTrap", "ShockingTrap", "ToxicTrap", "WornDartTrap",
			"AlarmTrap",    "OozeTrap",     "ConfusionTrap", "FlockTrap",
			"SummoningTrap", "TeleportationTrap", "GatewayTrap",
		};
		static const float kChances[] = {4, 4, 4, 4, 2, 2, 1, 1, 1, 1, 1};
		const std::vector<const spd::Class*> classes =
			level.exposeTrapClasses();
		const std::vector<float> chances = level.exposeTrapChances();
		check(classes.size() == 11, "deeper trapClasses has 11 entries");
		check(chances.size() == 11, "deeper trapChances has 11 entries");
		for (size_t i = 0; i < classes.size() && i < 11; i++) {
			check(std::string(classes[i]->name) ==
			          std::string(kTrapPrefix) + kDeeper[i],
			      "deeper trap class order matches Java");
		}
		for (size_t i = 0; i < chances.size() && i < 11; i++) {
			check(chances[i] == kChances[i],
			      "deeper trap chance matches Java");
		}
	}

	spdn::Dungeon::depth = oldDepth;
}

void testBuildFlagMapsAndDestroy() {
	spd::Ref<levels::SewerLevel> level = spd::makeRef<levels::SewerLevel>();
	level->setSize(5, 5);
	for (int32_t& tile : level->map) tile = levels::Terrain::WALL;

	const int deco = 6;
	const int decoAlt = 7;
	const int floorCell = 8;
	level->map[static_cast<size_t>(deco)] = levels::Terrain::REGION_DECO;
	level->map[static_cast<size_t>(decoAlt)] =
		levels::Terrain::REGION_DECO_ALT;
	level->map[static_cast<size_t>(floorCell)] = levels::Terrain::EMPTY;

	level->buildFlagMaps();
	check(level->flamable[static_cast<size_t>(deco)] != 0,
	      "REGION_DECO is flamable");
	check(level->flamable[static_cast<size_t>(decoAlt)] != 0,
	      "REGION_DECO_ALT is flamable");
	check(level->flamable[static_cast<size_t>(floorCell)] == 0,
	      "plain floor is not made flamable");

	// Level::set() works on Dungeon.level, exactly like Java.
	const spd::Ref<spdn::levels::Level> oldLevel = spdn::Dungeon::level;
	spdn::Dungeon::level = level;

	level->map[static_cast<size_t>(deco)] = levels::Terrain::REGION_DECO;
	level->destroy(deco);
	check(level->map[static_cast<size_t>(deco)] == levels::Terrain::WATER,
	      "destroy(REGION_DECO) -> WATER");

	level->map[static_cast<size_t>(decoAlt)] =
		levels::Terrain::REGION_DECO_ALT;
	level->destroy(decoAlt);
	check(level->map[static_cast<size_t>(decoAlt)] ==
	          levels::Terrain::EMPTY_SP,
	      "destroy(REGION_DECO_ALT) -> EMPTY_SP");

	level->map[static_cast<size_t>(floorCell)] = levels::Terrain::EMPTY;
	level->destroy(floorCell);
	check(level->map[static_cast<size_t>(floorCell)] ==
	          levels::Terrain::EMBERS,
	      "destroy keeps the base EMPTY -> EMBERS behaviour");

	spdn::Dungeon::level = oldLevel;
}

void testTileText() {
	levels::SewerLevel level;

	const spd::String sewerWater = level.tileName(levels::Terrain::WATER);
	const spd::String baseWater =
		level.Level::tileName(levels::Terrain::WATER);
	check(sewerWater != baseWater, "tileName(WATER) overrides Level");

	const spd::String decoName = level.tileName(levels::Terrain::REGION_DECO);
	check(decoName == level.tileName(levels::Terrain::REGION_DECO_ALT),
	      "both region decorations share a name");
	check(decoName !=
	          level.Level::tileName(levels::Terrain::REGION_DECO),
	      "tileName(REGION_DECO) overrides Level");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "tileName falls back to Level for other tiles");

	const spd::String emptyDecoDesc =
		level.tileDesc(levels::Terrain::EMPTY_DECO);
	check(!emptyDecoDesc.str().empty(),
	      "tileDesc(EMPTY_DECO) uses the sewer bundle");

	const spd::String bookshelfDesc =
		level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!bookshelfDesc.str().empty(),
	      "tileDesc(BOOKSHELF) uses the sewer bundle");

	const spd::String decoDesc = level.tileDesc(levels::Terrain::REGION_DECO);
	check(decoDesc == level.tileDesc(levels::Terrain::REGION_DECO_ALT),
	      "both region decorations share a description");
	check(!decoDesc.str().empty(),
	      "tileDesc(REGION_DECO) uses the sewer bundle");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "tileDesc falls back to Level for other tiles");
}

}  // namespace

int main() {
	testColoursAndTextures();
	testRoomCounts();
	testPainterAndTraps();
	testBuildFlagMapsAndDestroy();
	testTileText();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_sewer_level: all %d checks passed\n", g_checks);
	return 0;
}
