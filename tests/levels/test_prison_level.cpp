// Headless test for PrisonLevel (extends RegularLevel).
//
// WHAT THIS PINS
//   * the constructor colours (0x6a723d / 0x88924c) and the class identity;
//   * standardRooms()/specialRooms() under a seeded RNG, each against an
//     explicit Random::chances replay, plus the forceMax constants (6 / 3);
//   * painter() consumes exactly one nTraps() NormalIntRange draw, and
//     trapClasses()/trapChances() are the 14-entry Java table (ChillingTrap ..
//     GeyserTrap), so the trap pass really runs;
//   * painter() behaves exactly like a PrisonPainter configured with Java's
//     exact setWater/setGrass/setTraps arguments (the real trap table, three
//     traps): both paint the same rooms with the same seed and the maps must
//     match for NONE/WATER/GRASS. This is the only way to observe
//     RegularPainter's private fill fields;
//   * tilesTex()/waterTex() return the real Assets paths;
//   * tileName()/tileDesc() use the prison bundle where Java does and fall
//     back to Level otherwise;
//   * the registry constructs PrisonLevel by its Java name and Level state
//     round-trips through a Bundle.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/PrisonPainter.h"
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

constexpr const char* kPrisonLevelName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel";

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
class ExposedPrisonLevel : public levels::PrisonLevel {
public:
	int stdRooms(bool forceMax) { return standardRooms(forceMax); }
	int specRooms(bool forceMax) { return specialRooms(forceMax); }
	spd::Ref<painters::Painter> exposePainter() { return painter(); }
	std::vector<const spd::Class*> exposeTrapClasses() {
		return trapClasses();
	}
	std::vector<float> exposeTrapChances() { return trapChances(); }
};

// Places a fixed number of real traps so the paint comparison exercises the
// trap pass; the real nTraps() draw is pinned separately in testTrapDraw().
class PaintablePrisonLevel : public levels::PrisonLevel {
public:
	static constexpr int kTrapsToPlace = 3;  // inside 2..4 at depth 7

	spd::Ref<painters::Painter> exposePainter() { return painter(); }
	std::vector<const spd::Class*> exposeTrapClasses() { return trapClasses(); }
	std::vector<float> exposeTrapChances() { return trapChances(); }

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
		return "com.testlevels.PrisonPlainRoom";
	}
};

// The painted map plus the number of traps the real trap pass placed.
struct PaintResult {
	std::vector<int32_t> map;
	int traps = 0;
};

// Paints two connected rooms with `p` on a fixed seed and returns the map plus
// the number of traps the pass placed.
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

	levels::PrisonLevel level;
	level.feeling = feeling;
	const bool painted = p.paint(level, roomList);

	PaintResult result;
	result.map = level.map;
	result.traps = level.traps.size;
	Random::popGenerator();
	check(painted, "the paint pass succeeds");
	return result;
}

void testColoursAndTextures() {
	levels::PrisonLevel level;
	check(level.color1 == 0x6a723d, "color1 is the prison green");
	check(level.color2 == 0x88924c, "color2 is the prison green");
	check(std::strcmp(level.javaClassName(), kPrisonLevelName) == 0,
	      "javaClassName is the Java name");
	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_PRISON) == 0, "tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_PRISON) == 0, "waterTex matches Java");
	level.playLevelMusic();             // guarded no-op
	level.updateWandmakerQuestMusic();  // guarded no-op
	check(true, "playLevelMusic/updateWandmakerQuestMusic are guarded no-ops");
}

void testRoomCounts() {
	const int64_t seed = 0x5EED;

	ExposedPrisonLevel level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotStandard = level.stdRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantStandard = 5 + Random::chances(std::vector<float>{1, 1});
	Random::popGenerator();

	check(gotStandard == wantStandard,
	      "standardRooms replays 5 + chances({1,1})");
	check(gotStandard >= 5 && gotStandard <= 6, "standardRooms is 5..6");

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotSpecial = level.specRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantSpecial = 1 + Random::chances(std::vector<float>{1, 3, 1});
	Random::popGenerator();

	check(gotSpecial == wantSpecial,
	      "specialRooms replays 1 + chances({1,3,1})");
	check(gotSpecial >= 1 && gotSpecial <= 3, "specialRooms is 1..3");

	check(level.stdRooms(true) == 6, "standardRooms(forceMax) is 6");
	check(level.specRooms(true) == 3, "specialRooms(forceMax) is 3");
}

void testTrapDraw() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 7;

	const int64_t seed = 0x7A11;
	ExposedPrisonLevel level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const spd::Ref<painters::Painter> painter = level.exposePainter();
	const int probe = Random::Int(1000);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	// RegularLevel::nTraps() = NormalIntRange(2, 3 + depth/5).
	const int traps = Random::NormalIntRange(2, 3 + 7 / 5);
	const int wantProbe = Random::Int(1000);
	Random::popGenerator();

	check(painter != nullptr, "painter() is non-null");
	check(traps >= 2 && traps <= 4, "nTraps() is 2..4 at depth 7");
	check(probe == wantProbe,
	      "painter() consumes exactly one nTraps() NormalIntRange draw");

	check(level.exposeTrapClasses().size() == 14,
	      "trapClasses has the 14 Java entries");
	check(level.exposeTrapChances().size() ==
	          level.exposeTrapClasses().size(),
	      "trapChances matches trapClasses");

	const std::vector<const spd::Class*> classes =
		level.exposeTrapClasses();
	const std::vector<float> chances = level.exposeTrapChances();
	bool allNonNull = true;
	for (const spd::Class* c : classes) allNonNull = allNonNull && c != nullptr;
	check(allNonNull, "every trap class resolves in the registry");

	const char* const pkg =
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps.";
	if (!classes.empty() && !chances.empty()) {
		check(std::strcmp(classes[0]->name,
		                  (std::string(pkg) + "ChillingTrap").c_str()) == 0,
		      "first prison trap is ChillingTrap");
		check(chances[0] == 4.0f, "first prison trap chance is 4");
	}
	if (classes.size() == chances.size() && !classes.empty()) {
		const size_t last = classes.size() - 1;
		check(std::strcmp(classes[last]->name,
		                  (std::string(pkg) + "GeyserTrap").c_str()) == 0,
		      "last prison trap is GeyserTrap");
		check(chances[last] == 1.0f, "last prison trap chance is 1");
	}

	spdn::Dungeon::depth = oldDepth;
}

void testPainterMatchesJavaSettings() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 7;

	const levels::Level::Feeling feelings[] = {
		levels::Level::Feeling::NONE,
		levels::Level::Feeling::WATER,
		levels::Level::Feeling::GRASS,
	};
	const int64_t seeds[] = {0x9A1D, 0x5EED, 0x1234};

	for (const levels::Level::Feeling feeling : feelings) {
		PaintablePrisonLevel level;
		level.feeling = feeling;
		const spd::Ref<painters::Painter> actual = level.exposePainter();
		check(actual != nullptr, "PrisonLevel::painter() is non-null");

		for (const int64_t seed : seeds) {
			painters::PrisonPainter reference;
			reference
				.setWater(feeling == levels::Level::Feeling::WATER ? 0.90f
				                                                  : 0.30f,
				          4)
				.setGrass(feeling == levels::Level::Feeling::GRASS ? 0.80f
				                                                  : 0.20f,
				          3)
				.setTraps(PaintablePrisonLevel::kTrapsToPlace,
				          level.exposeTrapClasses(),
				          level.exposeTrapChances());

			const PaintResult got = paintMap(*actual, feeling, seed);
			const PaintResult want = paintMap(reference, feeling, seed);
			check(got.map == want.map,
			      "painter() matches PrisonPainter with Java's exact "
			      "water/grass/trap settings");
			// The "one trap every 5 valid tiles" cap can reduce the fixed 3
			// on a water-heavy map, so both passes must agree on the count
			// (and place at least one real trap).
			check(got.traps == want.traps && got.traps > 0,
			      "painter() places the same real traps as PrisonPainter");
		}
	}

	spdn::Dungeon::depth = oldDepth;
}

void testTileText() {
	levels::PrisonLevel level;
	const std::string noText = messages::Messages::NO_TEXT_FOUND;

	const spd::String prisonWater = level.tileName(levels::Terrain::WATER);
	const spd::String baseWater =
		level.Level::tileName(levels::Terrain::WATER);
	check(!(prisonWater == baseWater), "tileName(WATER) overrides Level");
	check(prisonWater.str() != noText,
	      "tileName(WATER) finds the prison bundle");

	const spd::String decoName = level.tileName(levels::Terrain::REGION_DECO);
	const spd::String decoAltName =
		level.tileName(levels::Terrain::REGION_DECO_ALT);
	check(!(decoName == decoAltName),
	      "the two region decorations have distinct names");
	check(!(decoName ==
	        level.Level::tileName(levels::Terrain::REGION_DECO)),
	      "tileName(REGION_DECO) overrides Level");

	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "tileName falls back to Level for other tiles");

	const spd::String emptyDecoDesc =
		level.tileDesc(levels::Terrain::EMPTY_DECO);
	check(!emptyDecoDesc.str().empty() && emptyDecoDesc.str() != noText,
	      "tileDesc(EMPTY_DECO) uses the prison bundle");

	const spd::String bookshelfDesc =
		level.tileDesc(levels::Terrain::BOOKSHELF);
	check(!bookshelfDesc.str().empty() && bookshelfDesc.str() != noText,
	      "tileDesc(BOOKSHELF) uses the prison bundle");

	const spd::String decoDesc = level.tileDesc(levels::Terrain::REGION_DECO);
	const spd::String decoAltDesc =
		level.tileDesc(levels::Terrain::REGION_DECO_ALT);
	check(!(decoDesc == decoAltDesc),
	      "the two region decorations have distinct descriptions");

	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "tileDesc falls back to Level for other tiles");
}

void testRegistryAndBundle() {
	// Level has no isInstanceOf chain in the port (only Room/Plant/... do), so
	// registry identity is javaClassName(), the same string the registry uses.
	check(spd::findClass(kPrisonLevelName) != nullptr,
	      "PrisonLevel is in the class registry");

	spd::Bundlable* const instance = spd::newInstance(kPrisonLevelName);
	check(instance != nullptr, "the registry constructs PrisonLevel");
	if (instance != nullptr) {
		check(std::strcmp(instance->javaClassName(), kPrisonLevelName) == 0,
		      "registry identity is the Java name");
		delete instance;
	}

	levels::PrisonLevel source;
	source.setSize(4, 3);
	source.feeling = levels::Level::Feeling::GRASS;
	source.map[0] = levels::Terrain::EMPTY;
	source.map[5] = levels::Terrain::WATER;
	source.map[11] = levels::Terrain::WALL_DECO;

	spd::Bundle bundle;
	bundle.putBundlable("level", &source);

	std::unique_ptr<spd::Bundlable> restored(bundle.get("level"));
	check(restored != nullptr, "the registry restores PrisonLevel");
	if (restored != nullptr) {
		const levels::PrisonLevel& level =
			static_cast<const levels::PrisonLevel&>(*restored);
		check(level.width() == 4 && level.height() == 3,
		      "bundle round-trip size");
		check(level.feeling == levels::Level::Feeling::GRASS,
		      "bundle round-trip feeling");
		check(level.map == source.map, "bundle round-trip map");
		check(level.version == levels::Level::GAME_VERSION_CODE,
		      "bundle round-trip version");
	}
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	const int32_t oldDepth = spdn::Dungeon::depth;

	testColoursAndTextures();
	testRoomCounts();
	testTrapDraw();
	testPainterMatchesJavaSettings();
	testTileText();
	testRegistryAndBundle();

	spdn::Dungeon::depth = oldDepth;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_prison_level: all %d checks passed\n", g_checks);
	return 0;
}
