// Headless test for CityLevel and HallsLevel (both extend RegularLevel).
//
// WHAT THIS PINS
//   * the constructor colours (city 0x4b6636/0xf2f2f2, halls 0x801500/0xa68521),
//     the class identity, and HallsLevel's depth-narrowed viewDistance
//     (min(26 - Dungeon.depth, base), including the negative range and the
//     DARKNESS challenge's base of 2);
//   * standardRooms()/specialRooms() under a seeded RNG, each against an
//     explicit Random::chances replay, plus the forceMax constants
//     (city 8/3, halls 9/3);
//   * painter() consumes exactly one nTraps() NormalIntRange draw, and
//     trapClasses()/trapChances() are the Java tables (City 17, Halls 18), so
//     the trap pass really runs;
//   * painter() behaves exactly like a CityPainter/HallsPainter configured with
//     Java's exact setWater/setGrass/setTraps arguments (the real trap table,
//     three traps): both paint the same rooms with the same seed and the maps
//     must match for NONE/WATER/GRASS. This is the only way to observe
//     RegularPainter's private fill fields;
//   * tilesTex()/waterTex() return the real Assets paths;
//   * tileName()/tileDesc() use the city/halls bundle where Java does and fall
//     back to Level otherwise;
//   * the registry constructs both classes by their Java names and Level state
//     round-trips through a Bundle.
//
// FATAL PATHS (documented, not run in-process): CityLevel::activateTransition()
// refuses every BRANCH_EXIT transition with throwJavaException(
// "UnsupportedOperationException", ...) because the Imp quest is unported, and
// delegates other types to Level::activateTransition(), itself a loud stub.
// Both abort the process, so they are not called here.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/HallsPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace painters = levels::painters;
namespace rooms = levels::rooms;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

constexpr const char* kCityLevelName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel";
constexpr const char* kHallsLevelName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Exposes the protected Java hooks the test drives. `this->` is needed for
// members of the dependent base.
template <class LevelT>
class ExposedLevel : public LevelT {
public:
	int stdRooms(bool forceMax) { return this->standardRooms(forceMax); }
	int specRooms(bool forceMax) { return this->specialRooms(forceMax); }
	spd::Ref<painters::Painter> exposePainter() { return this->painter(); }
	std::vector<const spd::Class*> exposeTrapClasses() {
		return this->trapClasses();
	}
	std::vector<float> exposeTrapChances() { return this->trapChances(); }
};

// Places a fixed number of real traps so the paint comparison exercises the
// trap pass; the real nTraps() draw is pinned separately in testTrapDraw().
template <class LevelT>
class PaintableLevel : public LevelT {
public:
	static constexpr int kTrapsToPlace = 3;  // inside 2..4 at depth 7

	spd::Ref<painters::Painter> exposePainter() { return this->painter(); }
	std::vector<const spd::Class*> exposeTrapClasses() {
		return this->trapClasses();
	}
	std::vector<float> exposeTrapChances() { return this->trapChances(); }

protected:
	int nTraps() override { return kTrapsToPlace; }
};

// A plain room: fills itself with EMPTY floor and marks its doors REGULAR.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override {
		painters::Painter::fill(level, *this, levels::Terrain::EMPTY);
		for (const spd::Ref<Door>& door : connected.values()) {
			if (door != nullptr) door->set(Door::Type::REGULAR);
		}
	}

	const char* javaClassName() const override {
		return "com.testlevels.CityHallsPlainRoom";
	}
};

// The painted map plus the number of traps the real trap pass placed.
struct PaintResult {
	std::vector<int32_t> map;
	int traps = 0;
};

// Paints two connected rooms with `p` on a fixed seed and returns the map plus
// the number of traps the pass placed.
template <class LevelT>
PaintResult paintMap(painters::Painter& p, levels::Level::Feeling feeling,
                     int64_t seed) {
	Random::resetGenerators();
	Random::pushGenerator(seed);

	PlainRoom first;
	PlainRoom second;
	// Share the x=9 edge so Room::addNeigbour() sees a zero-width intersect.
	first.set(0, 0, 9, 9);
	second.set(9, 0, 18, 9);
	(void)first.connect(second);

	spd::ArrayList<rooms::Room*> roomList;
	roomList.add(&first);
	roomList.add(&second);

	LevelT level;
	level.feeling = feeling;
	const bool painted = p.paint(level, roomList);

	PaintResult result;
	result.map = level.map;
	result.traps = level.traps.size;
	Random::popGenerator();
	check(painted, "the paint pass succeeds");
	return result;
}

// Java: min + Random.chances(weights), with forceMax constants.
template <class LevelT>
void checkRoomCounts(int forceStandard, int forceSpecial,
                     const std::vector<float>& standardWeights,
                     const std::vector<float>& specialWeights, int standardMin,
                     int standardMax, int specialMin, int specialMax) {
	const int64_t seed = 0x5EED;
	ExposedLevel<LevelT> level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotStandard = level.stdRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantStandard = standardMin + Random::chances(standardWeights);
	Random::popGenerator();

	check(gotStandard == wantStandard,
	      "standardRooms replays the Java Random.chances draw");
	check(gotStandard >= standardMin && gotStandard <= standardMax,
	      "standardRooms is in Java's range");

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotSpecial = level.specRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantSpecial = specialMin + Random::chances(specialWeights);
	Random::popGenerator();

	check(gotSpecial == wantSpecial,
	      "specialRooms replays the Java Random.chances draw");
	check(gotSpecial >= specialMin && gotSpecial <= specialMax,
	      "specialRooms is in Java's range");

	check(level.stdRooms(true) == forceStandard,
	      "standardRooms(forceMax) is Java's constant");
	check(level.specRooms(true) == forceSpecial,
	      "specialRooms(forceMax) is Java's constant");
}

// painter() must draw exactly the one nTraps() NormalIntRange and return the
// region's real trap table.
template <class LevelT>
void checkTrapDraw(int32_t depth, int expectedCount, const char* firstName) {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = depth;

	const int64_t seed = 0x7A11;
	ExposedLevel<LevelT> level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const spd::Ref<painters::Painter> painter = level.exposePainter();
	const int probe = Random::Int(1000);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	// RegularLevel::nTraps() = NormalIntRange(2, 3 + depth/5).
	const int traps = Random::NormalIntRange(2, 3 + depth / 5);
	const int wantProbe = Random::Int(1000);
	Random::popGenerator();

	check(painter != nullptr, "painter() is non-null");
	check(traps >= 2 && traps <= 3 + depth / 5,
	      "nTraps() is 2..3+depth/5");
	check(probe == wantProbe,
	      "painter() consumes exactly one nTraps() NormalIntRange draw");

	const std::vector<const spd::Class*> classes =
		level.exposeTrapClasses();
	const std::vector<float> chances = level.exposeTrapChances();
	check(static_cast<int>(classes.size()) == expectedCount,
	      "trapClasses has the Java entry count");
	check(chances.size() == classes.size(), "trapChances matches trapClasses");
	bool allNonNull = true;
	for (const spd::Class* c : classes) allNonNull = allNonNull && c != nullptr;
	check(allNonNull, "every trap class resolves in the registry");
	if (!classes.empty() && !chances.empty()) {
		const char* const pkg =
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.";
		check(std::strcmp(classes[0]->name, (std::string(pkg) + firstName)
		                                       .c_str()) == 0,
		      "first trap is the Java table's first entry");
		check(chances[0] == 4.0f, "first trap chance is 4");
		const size_t last = classes.size() - 1;
		check(std::strcmp(classes[last]->name,
		                  (std::string(pkg) + "GeyserTrap").c_str()) == 0,
		      "last trap is GeyserTrap");
		check(chances[last] == 1.0f, "last trap chance is 1");
	}

	spdn::Dungeon::depth = oldDepth;
}

void testCityIdentity() {
	levels::CityLevel level;
	check(level.color1 == 0x4b6636, "city color1 is the city green");
	check(level.color2 == 0xf2f2f2, "city color2 is the off-white");
	check(std::strcmp(level.javaClassName(), kCityLevelName) == 0,
	      "city javaClassName is the Java name");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_CITY) == 0,
	      "city tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_CITY) == 0,
	      "city waterTex matches Java");
	level.playLevelMusic();  // guarded no-op
	check(true, "city playLevelMusic is a guarded no-op");
}

void testHallsIdentity() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 21;

	levels::HallsLevel level;
	check(level.color1 == 0x801500, "halls color1 is the halls red");
	check(level.color2 == 0xa68521, "halls color2 is the halls gold");
	check(std::strcmp(level.javaClassName(), kHallsLevelName) == 0,
	      "halls javaClassName is the Java name");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_HALLS) == 0,
	      "halls tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_HALLS) == 0,
	      "halls waterTex matches Java");
	level.playLevelMusic();  // guarded no-op
	check(true, "halls playLevelMusic is a guarded no-op");

	spdn::Dungeon::depth = oldDepth;
}

// Java: viewDistance = Math.min(26 - Dungeon.depth, viewDistance), evaluated
// after the Level initializer (base 8, or 2 with the DARKNESS challenge).
void testHallsViewDistance() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	const int32_t oldChallenges = spdn::Dungeon::challenges;

	spdn::Dungeon::challenges = 0;
	const struct {
		int32_t depth;
		int32_t want;
	} cases[] = {
		{21, 5},  // min(5, 8)
		{24, 2},  // min(2, 8)
		{10, 8},  // min(16, 8) -- clamped to the base
		{30, -4}, // min(-4, 8) -- Java keeps the negative value
	};
	for (const auto& c : cases) {
		spdn::Dungeon::depth = c.depth;
		levels::HallsLevel level;
		check(level.viewDistance == c.want,
		      "halls viewDistance is min(26 - depth, 8)");
	}

	// With DARKNESS the Level initializer starts at 2; the depth clamp is
	// applied on top of that base.
	spdn::Dungeon::challenges = spdn::Challenges::DARKNESS;
	spdn::Dungeon::depth = 21;
	levels::HallsLevel dark;
	check(dark.viewDistance == 2, "halls viewDistance clamps DARKNESS's 2");

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::challenges = oldChallenges;
}

void testCityRoomCounts() {
	checkRoomCounts<levels::CityLevel>(8, 3, {1.0f, 3.0f, 1.0f},
	                                   {2.0f, 1.0f}, 6, 8, 2, 3);
}

void testHallsRoomCounts() {
	checkRoomCounts<levels::HallsLevel>(9, 3, {2.0f, 1.0f}, {1.0f, 1.0f},
	                                    8, 9, 2, 3);
}

void testCityTrapDraw() { checkTrapDraw<levels::CityLevel>(16, 17, "FrostTrap"); }

void testHallsTrapDraw() { checkTrapDraw<levels::HallsLevel>(21, 18, "FrostTrap"); }

void testCityPainterMatchesJavaSettings() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 16;

	const levels::Level::Feeling feelings[] = {
		levels::Level::Feeling::NONE,
		levels::Level::Feeling::WATER,
		levels::Level::Feeling::GRASS,
	};
	const int64_t seeds[] = {0x9A1D, 0x5EED, 0x1234};

	for (const levels::Level::Feeling feeling : feelings) {
		PaintableLevel<levels::CityLevel> level;
		level.feeling = feeling;
		const spd::Ref<painters::Painter> actual = level.exposePainter();
		check(actual != nullptr, "CityLevel::painter() is non-null");

		for (const int64_t seed : seeds) {
			painters::CityPainter reference;
			reference
				.setWater(feeling == levels::Level::Feeling::WATER ? 0.90f
				                                                  : 0.30f,
				          4)
				.setGrass(feeling == levels::Level::Feeling::GRASS ? 0.80f
				                                                 : 0.20f,
				          3)
				.setTraps(PaintableLevel<levels::CityLevel>::kTrapsToPlace,
				          level.exposeTrapClasses(),
				          level.exposeTrapChances());

			const PaintResult got =
				paintMap<levels::CityLevel>(*actual, feeling, seed);
			const PaintResult want =
				paintMap<levels::CityLevel>(reference, feeling, seed);
			check(got.map == want.map,
			      "city painter() matches CityPainter with Java's exact "
			      "water/grass/trap settings");
			// The "one trap every 5 valid tiles" cap can reduce the fixed 3
			// on a water-heavy map, so both passes must agree on the count
			// (and place at least one real trap).
			check(got.traps == want.traps && got.traps > 0,
			      "city painter() places the same real traps as CityPainter");
		}
	}

	spdn::Dungeon::depth = oldDepth;
}

void testHallsPainterMatchesJavaSettings() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 21;

	const levels::Level::Feeling feelings[] = {
		levels::Level::Feeling::NONE,
		levels::Level::Feeling::WATER,
		levels::Level::Feeling::GRASS,
	};
	const int64_t seeds[] = {0x9A1D, 0x5EED, 0x1234};

	for (const levels::Level::Feeling feeling : feelings) {
		PaintableLevel<levels::HallsLevel> level;
		level.feeling = feeling;
		const spd::Ref<painters::Painter> actual = level.exposePainter();
		check(actual != nullptr, "HallsLevel::painter() is non-null");

		for (const int64_t seed : seeds) {
			painters::HallsPainter reference;
			reference
				.setWater(feeling == levels::Level::Feeling::WATER ? 0.70f
				                                                  : 0.15f,
				          6)
				.setGrass(feeling == levels::Level::Feeling::GRASS ? 0.65f
				                                                 : 0.10f,
				          3)
				.setTraps(PaintableLevel<levels::HallsLevel>::kTrapsToPlace,
				          level.exposeTrapClasses(),
				          level.exposeTrapChances());

			const PaintResult got =
				paintMap<levels::HallsLevel>(*actual, feeling, seed);
			const PaintResult want =
				paintMap<levels::HallsLevel>(reference, feeling, seed);
			check(got.map == want.map,
			      "halls painter() matches HallsPainter with Java's exact "
			      "water/grass/trap settings");
			// The "one trap every 5 valid tiles" cap can reduce the fixed 3
			// on a water-heavy map, so both passes must agree on the count
			// (and place at least one real trap).
			check(got.traps == want.traps && got.traps > 0,
			      "halls painter() places the same real traps as HallsPainter");
		}
	}

	spdn::Dungeon::depth = oldDepth;
}

void testCityTileText() {
	levels::CityLevel level;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	const spd::String waterName = level.tileName(levels::Terrain::WATER);
	check(!(waterName == level.Level::tileName(levels::Terrain::WATER)),
	      "city tileName(WATER) overrides Level");
	check(waterName.str() != noText, "city tileName(WATER) finds the bundle");

	const spd::String highGrassName =
		level.tileName(levels::Terrain::HIGH_GRASS);
	check(!(highGrassName ==
	        level.Level::tileName(levels::Terrain::HIGH_GRASS)),
	      "city tileName(HIGH_GRASS) overrides Level");
	check(!(highGrassName == waterName),
	      "city WATER and HIGH_GRASS have distinct names");

	const spd::String decoName = level.tileName(levels::Terrain::REGION_DECO);
	const spd::String decoAltName =
		level.tileName(levels::Terrain::REGION_DECO_ALT);
	check(decoName == decoAltName,
	      "both city region decorations share one name");
	check(!(decoName ==
	        level.Level::tileName(levels::Terrain::REGION_DECO)),
	      "city tileName(REGION_DECO) overrides Level");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "city tileName falls back to Level for other tiles");

	const spd::String entranceDesc =
		level.tileDesc(levels::Terrain::ENTRANCE);
	check(!(entranceDesc ==
	        level.Level::tileDesc(levels::Terrain::ENTRANCE)),
	      "city tileDesc(ENTRANCE) overrides Level");
	check(entranceDesc.str() != noText,
	      "city tileDesc(ENTRANCE) finds the bundle");
	check(level.tileDesc(levels::Terrain::ENTRANCE_SP) == entranceDesc,
	      "city ENTRANCE and ENTRANCE_SP share one description");

	const spd::String exitDesc = level.tileDesc(levels::Terrain::EXIT);
	check(!(exitDesc == level.Level::tileDesc(levels::Terrain::EXIT)),
	      "city tileDesc(EXIT) overrides Level");

	const spd::String wallDecoDesc =
		level.tileDesc(levels::Terrain::WALL_DECO);
	check(wallDecoDesc == level.tileDesc(levels::Terrain::EMPTY_DECO),
	      "city WALL_DECO and EMPTY_DECO share the deco description");
	check(!wallDecoDesc.str().empty() && wallDecoDesc.str() != noText,
	      "city tileDesc(WALL_DECO) uses the bundle");

	const spd::String statueDesc = level.tileDesc(levels::Terrain::STATUE);
	check(statueDesc == level.tileDesc(levels::Terrain::STATUE_SP),
	      "city STATUE and STATUE_SP share one description");
	check(!(statueDesc == level.Level::tileDesc(levels::Terrain::STATUE)),
	      "city tileDesc(STATUE) overrides Level");

	const spd::String bookshelfDesc =
		level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!bookshelfDesc.str().empty() && bookshelfDesc.str() != noText,
	      "city tileDesc(BOOKSHELF) uses the bundle");

	const spd::String decoDesc = level.tileDesc(levels::Terrain::REGION_DECO);
	check(decoDesc == level.tileDesc(levels::Terrain::REGION_DECO_ALT),
	      "both city region decorations share one description");
	check(!decoDesc.str().empty() && decoDesc.str() != noText,
	      "city tileDesc(REGION_DECO) uses the bundle");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "city tileDesc falls back to Level for other tiles");
}

void testHallsTileText() {
	levels::HallsLevel level;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	const spd::String waterName = level.tileName(levels::Terrain::WATER);
	check(!(waterName == level.Level::tileName(levels::Terrain::WATER)),
	      "halls tileName(WATER) overrides Level");
	check(waterName.str() != noText, "halls tileName(WATER) finds the bundle");

	const spd::String grassName = level.tileName(levels::Terrain::GRASS);
	check(!(grassName == level.Level::tileName(levels::Terrain::GRASS)),
	      "halls tileName(GRASS) overrides Level");
	check(!(grassName == waterName),
	      "halls GRASS and WATER have distinct names");

	const spd::String highGrassName =
		level.tileName(levels::Terrain::HIGH_GRASS);
	check(!(highGrassName ==
	        level.Level::tileName(levels::Terrain::HIGH_GRASS)),
	      "halls tileName(HIGH_GRASS) overrides Level");
	check(!(highGrassName == grassName),
	      "halls GRASS and HIGH_GRASS have distinct names");

	const spd::String statueName = level.tileName(levels::Terrain::STATUE);
	check(statueName == level.tileName(levels::Terrain::STATUE_SP),
	      "halls STATUE and STATUE_SP share one name");
	check(!(statueName == level.Level::tileName(levels::Terrain::STATUE)),
	      "halls tileName(STATUE) overrides Level");

	const spd::String decoName = level.tileName(levels::Terrain::REGION_DECO);
	check(decoName == level.tileName(levels::Terrain::REGION_DECO_ALT),
	      "both halls region decorations share one name");
	check(!(decoName ==
	        level.Level::tileName(levels::Terrain::REGION_DECO)),
	      "halls tileName(REGION_DECO) overrides Level");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "halls tileName falls back to Level for other tiles");

	const spd::String waterDesc = level.tileDesc(levels::Terrain::WATER);
	check(!(waterDesc == level.Level::tileDesc(levels::Terrain::WATER)),
	      "halls tileDesc(WATER) overrides Level");
	check(waterDesc.str() != noText, "halls tileDesc(WATER) finds the bundle");

	const spd::String statueDesc = level.tileDesc(levels::Terrain::STATUE);
	check(statueDesc == level.tileDesc(levels::Terrain::STATUE_SP),
	      "halls STATUE and STATUE_SP share one description");

	const spd::String bookshelfDesc =
		level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!bookshelfDesc.str().empty() && bookshelfDesc.str() != noText,
	      "halls tileDesc(BOOKSHELF) uses the bundle");

	const spd::String decoDesc = level.tileDesc(levels::Terrain::REGION_DECO);
	check(decoDesc == level.tileDesc(levels::Terrain::REGION_DECO_ALT),
	      "both halls region decorations share one description");
	check(!decoDesc.str().empty() && decoDesc.str() != noText,
	      "halls tileDesc(REGION_DECO) uses the bundle");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "halls tileDesc falls back to Level for other tiles");
}

// The registry constructs the class by its Java name and Level state
// round-trips through a Bundle.
template <class LevelT>
void checkRegistryAndBundle(const char* javaName) {
	check(spd::findClass(javaName) != nullptr,
	      "the level is in the class registry");

	spd::Bundlable* const instance = spd::newInstance(javaName);
	check(instance != nullptr, "the registry constructs the level");
	if (instance != nullptr) {
		check(std::strcmp(instance->javaClassName(), javaName) == 0,
		      "registry identity is the Java name");
		delete instance;
	}

	LevelT source;
	source.setSize(4, 3);
	source.feeling = levels::Level::Feeling::GRASS;
	source.map[0] = levels::Terrain::EMPTY;
	source.map[5] = levels::Terrain::HIGH_GRASS;
	source.map[11] = levels::Terrain::REGION_DECO;

	spd::Bundle bundle;
	bundle.putBundlable("level", &source);

	std::unique_ptr<spd::Bundlable> restored(bundle.get("level"));
	check(restored != nullptr, "the registry restores the level");
	if (restored != nullptr) {
		const LevelT& level = static_cast<const LevelT&>(*restored);
		check(level.width() == 4 && level.height() == 3,
		      "bundle round-trip size");
		check(level.feeling == levels::Level::Feeling::GRASS,
		      "bundle round-trip feeling");
		check(level.map == source.map, "bundle round-trip map");
		check(level.version == levels::Level::GAME_VERSION_CODE,
		      "bundle round-trip version");
	}
}

void testRegistryAndBundle() {
	checkRegistryAndBundle<levels::CityLevel>(kCityLevelName);
	checkRegistryAndBundle<levels::HallsLevel>(kHallsLevelName);
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	const int32_t oldDepth = spdn::Dungeon::depth;
	const int32_t oldChallenges = spdn::Dungeon::challenges;

	testCityIdentity();
	testHallsIdentity();
	testHallsViewDistance();
	testCityRoomCounts();
	testHallsRoomCounts();
	testCityTrapDraw();
	testHallsTrapDraw();
	testCityPainterMatchesJavaSettings();
	testHallsPainterMatchesJavaSettings();
	testCityTileText();
	testHallsTileText();
	testRegistryAndBundle();

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::challenges = oldChallenges;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_city_halls_level: all %d checks passed\n", g_checks);
	return 0;
}
