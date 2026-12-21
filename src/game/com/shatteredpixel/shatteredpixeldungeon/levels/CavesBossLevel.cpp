// SPD-MCU -- port of ...levels.CavesBossLevel (SPN v4.0.3).
// See CavesBossLevel.h for the scope, the guards and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesBossLevel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CavesPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel";
const char* const kPylonEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"PylonEnergy";
const char* const kCityEntranceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"CityEntrance";
const char* const kEntranceTerrainName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"EntranceTerrain";
const char* const kEntranceOverhangName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"EntranceOverhang";
const char* const kArenaVisualsName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"ArenaVisuals";

// Classes this file names only as strings (or through templates).
const char* const kDM300Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";
const char* const kPylonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";
const char* const kElectricityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kHazardAssistTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Linker anchors (see the static-archive rule). Never called; the volatile
// pointer keeps the lambda -- and so the referenced class's TU -- alive.
spd::Ref<actors::blobs::Electricity> (*volatile const kLinkElectricity)() =
	[]() { return spd::makeRef<actors::blobs::Electricity>(); };
spd::Ref<traps::Trap::HazardAssistTracker> (*volatile const
	kLinkHazardAssistTracker)() = []() {
	return spd::makeRef<traps::Trap::HazardAssistTracker>();
};

// Registered by hand, so the generated registry drops the stubs. The literals
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegisteredLevel = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel",
	CavesBossLevel);
const bool kRegisteredEnergy = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"PylonEnergy",
	CavesBossLevel::PylonEnergy);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences Java does (it NPEs on null; the
// port refuses loudly instead of touching a null Ref).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Dungeon.hero for the direct dereferences Java does.
actors::Char& heroOrThrow(const char* method) {
	actors::Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", method);
	}
	return *hero;
}

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}

// Java indexes int[] unchecked: an out-of-range cell is an
// ArrayIndexOutOfBoundsException, never undefined behaviour.
int32_t& mapAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside the %d-cell map",
			where, cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

int32_t mapAt(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside the %d-cell map",
			where, cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

bool flagAt(const BoolArray& array, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d outside %d", where, cell,
		                        static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

int32_t blobAt(const std::vector<int32_t>& array, int32_t cell,
               const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, cell,
		                        static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)];
}

void blobSet(std::vector<int32_t>& array, int32_t cell, int32_t value,
             const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, cell,
		                        static_cast<int>(array.size()));
	}
	array[static_cast<size_t>(cell)] = value;
}

// The CustomTilemap data loops index Java arrays unchecked. Same checked
// access as blobAt/blobSet above, under the names the other tilemap ports use
// (DemonSpawnerRoom).
void javaSet(std::vector<int32_t>& array, int32_t index, int32_t value,
             const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, index,
		                        static_cast<int>(array.size()));
	}
	array[static_cast<size_t>(index)] = value;
}

template <size_t N>
int16_t javaGet(const std::array<int16_t, N>& array, int32_t index,
                const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= N) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, index,
		                        static_cast<int>(N));
	}
	return array[static_cast<size_t>(index)];
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A null target is
// Java's null (the factory refuses with an NPE); a char without a shared owner
// cannot yield a Ref, so refuse first.
spd::Ref<actors::Char> refOf(actors::Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<actors::Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s has no shared owner, so Buff cannot take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// The registry entry for the nested blob. It lives in this TU together with
// the SPD_REGISTER_CLASS above.
const spd::Class* pylonEnergyClass(const char* where) {
	const spd::Class* const cls = spd::findClass(kPylonEnergyName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: CavesBossLevel$PylonEnergy is not registered", where);
	}
	return cls;
}

// Messages.get(CavesBossLevel.class, ...) chain: Object -> Level ->
// CavesBossLevel (the class extends Level directly).
const messages::MessageClass* cavesBossMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kBossClass{kName, &kLevelClass};
	return &kBossClass;
}

// Messages.get(CavesLevel.class, ...) chain: CavesLevel -> RegularLevel ->
// Level -> Object.
const messages::MessageClass* cavesLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCavesClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel",
		&kRegularClass};
	return &kCavesClass;
}

// Messages.get(CityLevel.class, ...) chain: CityLevel -> RegularLevel ->
// Level -> Object.
const messages::MessageClass* cityLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCityClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel",
		&kRegularClass};
	return &kCityClass;
}

// -fno-rtti stand-in for `x instanceof Name` where the class has no
// subclasses: the dotted Java name is the class identity.
bool isNamed(const actors::Char* ch, const char* javaName) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), javaName) == 0;
}

// ---------------------------------------------------------------------------
// Entrance / corner stamp tables (Java :487-646). They are private static
// fields of CavesBossLevel; the C++ keeps them file-local to the .cpp.
// ---------------------------------------------------------------------------

// used when a tile shouldn't be changed
constexpr int16_t N = -1;
constexpr int16_t W = Terrain::WALL;
constexpr int16_t E = Terrain::EMPTY;
constexpr int16_t S = Terrain::EMPTY_SP;

const std::array<std::array<int16_t, 64>, 4> entranceVariants = {{
	{{
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, N, N, N,
		N, N, N, N, W, E, W, W,
		N, N, N, W, W, E, W, W,
		N, N, W, W, E, E, E, E,
		N, N, E, E, E, W, W, E,
		N, N, W, W, E, W, E, E,
		N, N, W, W, E, E, E, E,
	}},
	{{
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, E, E, E,
		N, N, N, W, E, W, W, E,
		N, N, N, E, E, E, E, E,
		N, N, E, W, E, W, W, E,
		N, N, E, W, E, W, E, E,
		N, N, E, E, E, E, E, E,
	}},
	{{
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, N, N, N,
		N, N, N, W, W, E, W, W,
		N, N, N, W, W, E, W, W,
		N, N, N, E, E, E, E, E,
		N, N, N, W, W, E, W, E,
		N, N, N, W, W, E, E, E,
	}},
	{{
		N, N, N, N, N, N, N, N,
		N, N, N, N, N, N, N, E,
		N, N, N, N, N, N, W, E,
		N, N, N, N, N, W, W, E,
		N, N, N, N, W, W, W, E,
		N, N, N, W, W, W, W, E,
		N, N, W, W, W, W, E, E,
		N, E, E, E, E, E, E, E,
	}},
}};

const std::array<std::array<int16_t, 100>, 4> cornerVariants = {{
	{{
		W, W, W, W, W, W, W, W, W, W,
		W, S, S, S, E, E, E, W, W, W,
		W, S, S, S, W, W, E, E, W, W,
		W, S, S, S, W, W, W, E, E, W,
		W, E, W, W, W, W, W, W, E, N,
		W, E, W, W, W, W, W, N, N, N,
		W, E, E, W, W, W, N, N, N, N,
		W, W, E, E, W, N, N, N, N, N,
		W, W, W, E, E, N, N, N, N, N,
		W, W, W, W, N, N, N, N, N, N,
	}},
	{{
		W, W, W, W, W, W, W, W, W, W,
		W, S, S, S, W, W, W, W, W, W,
		W, S, S, S, E, E, E, E, E, W,
		W, S, S, S, W, W, W, W, E, E,
		W, W, E, W, W, W, W, W, W, E,
		W, W, E, W, W, W, W, N, N, N,
		W, W, E, W, W, W, N, N, N, N,
		W, W, E, W, W, N, N, N, N, N,
		W, W, E, E, W, N, N, N, N, N,
		W, W, W, E, E, N, N, N, N, N,
	}},
	{{
		W, W, W, W, W, W, W, W, W, W,
		W, S, S, S, W, W, W, W, W, W,
		W, S, S, S, E, E, E, E, W, W,
		W, S, S, S, W, W, W, E, W, W,
		W, W, E, W, W, W, W, E, W, N,
		W, W, E, W, W, W, W, E, E, N,
		W, W, E, W, W, W, N, N, N, N,
		W, W, E, E, E, E, N, N, N, N,
		W, W, W, W, W, E, N, N, N, N,
		W, W, W, W, N, N, N, N, N, N,
	}},
	{{
		W, W, W, W, W, W, W, W, W, W,
		W, S, S, S, W, W, W, W, W, W,
		W, S, S, S, E, E, E, W, W, W,
		W, S, S, S, W, W, E, W, W, W,
		W, W, E, W, W, W, E, W, W, N,
		W, W, E, W, W, W, E, E, N, N,
		W, W, E, E, E, E, E, N, N, N,
		W, W, W, W, W, E, N, N, N, N,
		W, W, W, W, W, N, N, N, N, N,
		W, W, W, W, N, N, N, N, N, N,
	}},
}};

// Java: unseal()'s anonymous Callback (:368-378) -- end the music once the 5s
// fade-out completes.
class EndMusicCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override { Music::instance().end(); }
};

}  // namespace

// ---------------------------------------------------------------------------
// Statics (:106-112)
// ---------------------------------------------------------------------------

spd::game::com::watabou::utils::Rect CavesBossLevel::diggableArea(2, 11, 31, 40);
spd::game::com::watabou::utils::Rect CavesBossLevel::mainArena(5, 14, 28, 37);
spd::game::com::watabou::utils::Rect CavesBossLevel::gate(14, 13, 19, 14);
std::array<int32_t, 4> CavesBossLevel::pylonPositions = {
	4 + 13 * CavesBossLevel::WIDTH, 28 + 13 * CavesBossLevel::WIDTH,
	4 + 37 * CavesBossLevel::WIDTH, 28 + 37 * CavesBossLevel::WIDTH};

actors::sprites::CharSprite* CavesBossLevel::PylonEnergy::energySourceSprite =
	nullptr;

// Java's instance initializer (:75-78).
CavesBossLevel::CavesBossLevel() {
	color1 = 0x534f3e;
	color2 = 0xb9d661;
}

const char* CavesBossLevel::javaClassName() const { return kName; }

// Java: @Override public void playLevelMusic() (:80-94)
void CavesBossLevel::playLevelMusic() {
	if (locked) {
		if (ui::BossHealthBar::isBleeding()) {
			Music::instance().play(Assets::Music::CAVES_BOSS_FINALE, true);
		} else {
			Music::instance().play(Assets::Music::CAVES_BOSS, true);
		}
		// if wall isn't broken
	} else if (map[static_cast<std::size_t>(14 + 13 * width())] ==
	           Terrain::CUSTOM_DECO) {
		Music::instance().end();
	} else {
		Music::instance().playTracks(
			CavesLevel::CAVES_TRACK_LIST.data(),
			CavesLevel::CAVES_TRACK_CHANCES.data(),
			static_cast<int>(CavesLevel::CAVES_TRACK_LIST.size()), false);
	}
}

// Java: @Override public String tilesTex() (:96-99)
const char* CavesBossLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_CAVES. nullptr is the base class's
	// safe value (CavesLevel does the same).
	return nullptr;
}

// Java: @Override public String waterTex() (:101-104)
const char* CavesBossLevel::waterTex() const {
	// unported: Assets.Environment.WATER_CAVES.
	return nullptr;
}

// ---------------------------------------------------------------------------
// build() (:116-194)
// ---------------------------------------------------------------------------

bool CavesBossLevel::build() {
	setSize(WIDTH, HEIGHT);

	painters::Painter::fill(*this, gate, Terrain::CUSTOM_DECO);

	// set up main boss arena
	painters::Painter::fillEllipse(*this, mainArena, Terrain::EMPTY);

	const int w = width();
	const BoolArray patch = Patch::generate(w, height() - 14, 0.15f, 2, true);
	for (int i = 14 * w; i < length(); i++) {
		if (mapAt(*this, i, "CavesBossLevel::build") == Terrain::EMPTY) {
			if (patch[static_cast<size_t>(i - 14 * w)] != 0) {
				mapAt(*this, i, "CavesBossLevel::build") = Terrain::WATER;
			} else if (Random::Int(
						   Dungeon::isChallenged(Challenges::STRONGER_BOSSES)
							   ? 4
							   : 8) == 0) {
				mapAt(*this, i, "CavesBossLevel::build") =
					Terrain::INACTIVE_TRAP;
			}
		}
	}

	buildEntrance();
	buildCorners();

	// Java: new CavesPainter().paint(this, null) -- the no-rooms paint path.
	painters::CavesPainter cavesPainter;
	cavesPainter.paint(*this);

	// setup exit area above main boss arena
	painters::Painter::fill(*this, 0, 3, width(), 4, Terrain::CHASM);
	painters::Painter::fill(*this, 6, 7, 21, 1, Terrain::CHASM);
	painters::Painter::fill(*this, 9, 3, 1, 6, Terrain::REGION_DECO_ALT);
	painters::Painter::fill(*this, 23, 3, 1, 6, Terrain::REGION_DECO_ALT);
	painters::Painter::fill(*this, 10, 8, 13, 1, Terrain::CHASM);
	painters::Painter::fill(*this, 12, 9, 9, 1, Terrain::CHASM);
	painters::Painter::fill(*this, 13, 10, 7, 1, Terrain::CHASM);
	painters::Painter::fill(*this, 14, 3, 5, 10, Terrain::EMPTY);

	// fill in special floor, statues, and exits
	painters::Painter::fill(*this, 15, 2, 3, 3, Terrain::EMPTY_SP);
	painters::Painter::fill(*this, 15, 5, 3, 1, Terrain::STATUE);
	painters::Painter::fill(*this, 15, 7, 3, 1, Terrain::STATUE);
	painters::Painter::fill(*this, 15, 9, 3, 1, Terrain::STATUE);
	painters::Painter::fill(*this, 16, 5, 1, 6, Terrain::EMPTY_SP);
	painters::Painter::fill(*this, 15, 0, 3, 3, Terrain::EXIT);

	const int exitCell = 16 + 2 * width();
	const spd::Ref<features::LevelTransition> exitTransition =
		spd::makeRef<features::LevelTransition>(
			*this, exitCell, features::LevelTransition::Type::REGULAR_EXIT);
	exitTransition->set(14, 0, 18, 2);
	transitions.add(exitTransition);

	const spd::Ref<CityEntrance> cityEntrance = spd::makeRef<CityEntrance>();
	cityEntrance->setRect(0, 0, width(), 11);
	customTiles.add(cityEntrance);

	const spd::Ref<EntranceTerrain> entranceTerrain =
		spd::makeRef<EntranceTerrain>();
	entranceTerrain->setRect(WIDTH / 2 - 2, 0, 5, 11);
	customTerrain.add(entranceTerrain);

	const spd::Ref<EntranceOverhang> entranceOverhang =
		spd::makeRef<EntranceOverhang>();
	entranceOverhang->setRect(0, 0, width(), 11);
	customWalls.add(entranceOverhang);

	customArenaVisuals = spd::makeRef<ArenaVisuals>();
	customArenaVisuals->setRect(0, 12, width(), 27);
	customTiles.add(customArenaVisuals);

	// ensures that all pylons can be reached without stepping over water or
	// wires
	BoolArray pass(static_cast<size_t>(length()), 0);
	for (int i = 0; i < length(); i++) {
		const int32_t terr = mapAt(*this, i, "CavesBossLevel::build");
		pass[static_cast<size_t>(i)] =
			(terr == Terrain::EMPTY || terr == Terrain::EMPTY_SP ||
			 terr == Terrain::EMPTY_DECO)
				? 1
				: 0;
	}
	PathFinder::buildDistanceMap(16 + 25 * width(), pass);
	for (const int32_t pylonPos : pylonPositions) {
		if (PathFinder::distance[static_cast<size_t>(pylonPos)] ==
		    std::numeric_limits<int32_t>::max()) {
			return false;
		}
	}
	return true;
}

// Java: private void buildEntrance() (:543-567)
void CavesBossLevel::buildEntrance() {
	const int entranceCell = 16 + 25 * width();

	// entrance area
	int NW = entranceCell - 7 - 7 * width();
	int NE = entranceCell + 7 - 7 * width();
	int SE = entranceCell + 7 + 7 * width();
	int SW = entranceCell - 7 + 7 * width();

	const std::array<int16_t, 64>& entranceTiles =
		Random::oneOf(entranceVariants.data(), entranceVariants.size());
	for (int i = 0; i < 64; i++) {
		if (i % 8 == 0 && i != 0) {
			NW += (width() - 8);
			NE += (width() + 8);
			SE -= (width() - 8);
			SW -= (width() + 8);
		}

		if (entranceTiles[static_cast<size_t>(i)] != N) {
			const int16_t tile = entranceTiles[static_cast<size_t>(i)];
			mapAt(*this, NW, "CavesBossLevel::buildEntrance") = tile;
			mapAt(*this, NE, "CavesBossLevel::buildEntrance") = tile;
			mapAt(*this, SE, "CavesBossLevel::buildEntrance") = tile;
			mapAt(*this, SW, "CavesBossLevel::buildEntrance") = tile;
		}
		NW++;
		NE--;
		SW++;
		SE--;
	}

	painters::Painter::set(*this, entranceCell, Terrain::ENTRANCE);
	transitions.add(spd::makeRef<features::LevelTransition>(
		*this, entranceCell,
		features::LevelTransition::Type::REGULAR_ENTRANCE));
}

// Java: private void buildCorners() (:628-646)
void CavesBossLevel::buildCorners() {
	int NW = 2 + 11 * width();
	int NE = 30 + 11 * width();
	int SE = 30 + 39 * width();
	int SW = 2 + 39 * width();

	const std::array<int16_t, 100>& cornerTiles =
		Random::oneOf(cornerVariants.data(), cornerVariants.size());
	for (int i = 0; i < 100; i++) {
		if (i % 10 == 0 && i != 0) {
			NW += (width() - 10);
			NE += (width() + 10);
			SE -= (width() - 10);
			SW -= (width() + 10);
		}

		if (cornerTiles[static_cast<size_t>(i)] != N) {
			const int16_t tile = cornerTiles[static_cast<size_t>(i)];
			mapAt(*this, NW, "CavesBossLevel::buildCorners") = tile;
			mapAt(*this, NE, "CavesBossLevel::buildCorners") = tile;
			mapAt(*this, SE, "CavesBossLevel::buildCorners") = tile;
			mapAt(*this, SW, "CavesBossLevel::buildCorners") = tile;
		}
		NW++;
		NE--;
		SW++;
		SE--;
	}
}

// ---------------------------------------------------------------------------
// Creation (:207-235)
// ---------------------------------------------------------------------------

// Java: @Override protected void createMobs() (:207-214)
void CavesBossLevel::createMobs() {
	for (const int32_t pylonPos : pylonPositions) {
		const spd::Ref<actors::mobs::Pylon> pylon =
			spd::makeRef<actors::mobs::Pylon>();
		pylon->pos = pylonPos;
		mobs.add(pylon);
	}
}

// Java: @Override public Actor addRespawner() (:216-219) -- return null.
spd::Ref<actors::Actor> CavesBossLevel::addRespawner() { return nullptr; }

// Java: @Override protected void createItems() (:221-235)
void CavesBossLevel::createItems() {
	// Java (:221-235):
	//   Random.pushGenerator(Random.Long());
	//   ArrayList<Item> bonesItems = Bones.get();
	//   if (bonesItems != null) {
	//       int pos; do { pos = randomRespawnCell(null); }
	//       while (pos == entrance());
	//       for (Item i : bonesItems)
	//           drop(i, pos).setHauntedIfCursed().type = Heap.Type.REMAINS;
	//   }
	//   Random.popGenerator();
	Random::pushGenerator(Random::Long());
	{
		const std::optional<spd::ArrayList<spd::Ref<items::Item>>> bonesItems =
			Bones::get();
		if (bonesItems.has_value()) {
			int pos;
			do {
				pos = randomRespawnCell(nullptr);
			} while (pos == entrance());
			for (const spd::Ref<items::Item>& i : bonesItems->vec()) {
				drop(i, pos)->setHauntedIfCursed().type =
					items::Heap::Type::REMAINS;
			}
		}
	}
	Random::popGenerator();
}

// Java: @Override public int randomRespawnCell( Char ch ) (:237-254)
int CavesBossLevel::randomRespawnCell(actors::Char* ch) {
	spd::ArrayList<int32_t> candidates;
	const int entranceCell = entrance();
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int cell = entranceCell + i;
		if (flagAt(passable, cell, "CavesBossLevel::randomRespawnCell") &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     flagAt(openSpace, cell, "CavesBossLevel::randomRespawnCell"))) {
			candidates.add(cell);
		}
	}

	if (candidates.isEmpty()) {
		return -1;
	}
	return *Random::element(candidates.vec());
}

// Java: @Override public boolean setCellToWater(boolean includeTraps, int cell)
// (:256-265)
bool CavesBossLevel::setCellToWater(bool includeTraps, int cell) {
	levels::Level& level = levelOrThrow("CavesBossLevel::setCellToWater");
	for (const int32_t pylonPos : pylonPositions) {
		if (level.distance(cell, pylonPos) <= 1) {
			return false;
		}
	}
	return Level::setCellToWater(includeTraps, cell);
}

// Java: @Override public boolean invalidHeroPos(int tile) (:267-279)
bool CavesBossLevel::invalidHeroPos(int tile) const {
	// hero cannot be above gate, or above arena, when gate is closed
	if (mapAt(*this, gate.left + gate.top * width(),
	          "CavesBossLevel::invalidHeroPos") == Terrain::CUSTOM_DECO) {
		const Point p = cellToPoint(tile);
		if (p.y < diggableArea.top) {
			return true;
		} else if (p.y < gate.bottom && p.x >= gate.left && p.x < gate.right) {
			return true;
		}
	}
	return Level::invalidHeroPos(tile);
}

// Java: @Override public void occupyCell(Char ch) (:281-295)
void CavesBossLevel::occupyCell(actors::Char& ch) {
	// seal the level when the hero moves near to a pylon, the level isn't
	// already sealed, and the gate hasn't been destroyed
	const int gatePos = pointToCell(Point(gate.left, gate.top));
	if (&ch == Dungeon::heroChar() && !locked &&
	    flagAt(solid, gatePos, "CavesBossLevel::occupyCell")) {
		levels::Level& level = levelOrThrow("CavesBossLevel::occupyCell");
		for (const int32_t pylonPos : pylonPositions) {
			if (level.distance(ch.pos, pylonPos) <= 3) {
				seal();
				break;
			}
		}
	}

	Level::occupyCell(ch);
}

// ---------------------------------------------------------------------------
// Seal / unseal (:297-380)
// ---------------------------------------------------------------------------

// Java: @Override public void seal() (:297-346)
void CavesBossLevel::seal() {
	// The base body sets `locked` and affects the hero's LockedFloor buff.
	// The buff is a hero-owned effect whose port is a loud stub, so this
	// call aborts until it lands; the CavesBossLevel-specific body below is
	// reachable when the level is already locked (Java's no-op branch).
	Level::seal();
	Statistics::qualifiedForBossChallengeBadge = true;

	const int entranceCell = entrance();
	Level::set(entranceCell, Terrain::WALL, this);

	levels::Level& level = levelOrThrow("CavesBossLevel::seal");
	const spd::Ref<items::Heap> heap = level.heaps.get(entranceCell);
	while (heap != nullptr && !heap->isEmpty()) {
		int n;
		do {
			n = entranceCell +
			    PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
		} while (!flagAt(level.passable, n, "CavesBossLevel::seal"));
		// Java (:305-313): Heap dropped = Dungeon.level.drop(heap.pickUp(), n);
		//                  dropped.seen = heap.seen;
		const spd::Ref<items::Heap> dropped = level.drop(heap->pickUp(), n);
		dropped->seen = heap->seen;
	}

	actors::Char* const ch = actors::Actor::findChar(entranceCell);
	if (ch != nullptr) {
		int n;
		do {
			n = entranceCell +
			    PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
		} while (!flagAt(level.passable, n, "CavesBossLevel::seal"));
		ch->pos = n;
		// Java: ch.sprite.place(n); -- the sprite package is unported, so a
		// null sprite is the only representable state.
		if (ch->sprite != nullptr) {
			unportedMethod("CavesBossLevel::seal()",
			               "CharSprite::place (CavesBossLevel.java:322)");
		}
	}

	scenes::GameScene::updateMap(entranceCell);
	Dungeon::observe();

	// Java: CellEmitter.get(entrance).start(Speck.factory(Speck.ROCK), ...);
	//       Sample.INSTANCE.play(Assets.Sounds.ROCKS); -- unported VFX/SFX.
	scenes::PixelScene::shake(3.0f, 0.7f);

	const spd::Ref<actors::mobs::DM300> boss =
		spd::makeRef<actors::mobs::DM300>();
	boss->state = boss->WANDERING;
	do {
		const Point p = *Random::element(mainArena.getPoints().vec());
		boss->pos = pointToCell(p);
	} while (!flagAt(openSpace, boss->pos, "CavesBossLevel::seal") ||
	         mapAt(*this, boss->pos, "CavesBossLevel::seal") ==
	             Terrain::EMPTY_SP ||
	         actors::Actor::findChar(boss->pos) != nullptr);
	mobs.add(boss);
	// Java: GameScene.add(boss). In a headless world GameScene.scene is null,
	// so the Java body is only `Dungeon.level.mobs.add(boss)` -- the sprite,
	// Actor.addDelayed and spendToWhole tail runs only with a live scene and
	// is unported here.

	// Java: Game.runOnRenderThread(... Music CAVES_BOSS ...). There is no
	// render thread in the port, so it runs inline.
	Music::instance().play(Assets::Music::CAVES_BOSS, true);
}

// Java: @Override public void unseal() (:348-380)
void CavesBossLevel::unseal() {
	// Same base-body note as seal(): with `locked` still set the base detach
	// of LockedFloor is a loud stub. Java's second unseal is a base no-op.
	Level::unseal();

	const spd::Ref<actors::blobs::Blob> energy =
		blobs.get(pylonEnergyClass("CavesBossLevel::unseal"));
	if (energy == nullptr) {
		// Java: blobs.get(PylonEnergy.class) is null -> NPE on fullyClear().
		spd::throwJavaException(
			"NullPointerException",
			"CavesBossLevel::unseal(): no PylonEnergy blob is present");
	}
	energy->fullyClear();

	Level::set(entrance(), Terrain::ENTRANCE, this);
	const int row = gate.top * width();
	for (int j = gate.left; j < gate.right; j++) {
		Level::set(row + j, Terrain::EMPTY, this);
		// Java: if (Dungeon.level.heroFOV[i+j]) CellEmitter.get(i+j)
		//           .burst(BlastParticle.FACTORY, 10); -- unported VFX.
	}
	scenes::GameScene::updateMap();

	if (customArenaVisuals != nullptr) {
		customArenaVisuals->updateState();
	}

	Dungeon::observe();

	// Java: Game.runOnRenderThread(... Music fadeOut(5f, -> end()) ...). The
	// fade is armed inline instead of on a render thread.
	Music::instance().fadeOut(5.0f, spd::makeRef<EndMusicCallback>());
}

// ---------------------------------------------------------------------------
// Pylons (:382-426)
// ---------------------------------------------------------------------------

// Java: public void activatePylon() (:382-409)
void CavesBossLevel::activatePylon() {
	spd::ArrayList<spd::Ref<actors::mobs::Pylon>> pylons;
	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		if (isNamed(m.get(), kPylonName) &&
		    m->alignment == actors::Char::Alignment::NEUTRAL) {
			pylons.add(std::static_pointer_cast<actors::mobs::Pylon>(m));
		}
	}

	if (pylons.size() == 1) {
		pylons.get(0)->activate();
	} else if (!pylons.isEmpty()) {
		spd::Ref<actors::mobs::Pylon> closest;
		actors::Char& hero = heroOrThrow("CavesBossLevel::activatePylon");
		for (const spd::Ref<actors::mobs::Pylon>& p : pylons) {
			if (closest == nullptr ||
			    trueDistance(p->pos, hero.pos) <
			        trueDistance(closest->pos, hero.pos)) {
				closest = p;
			}
		}
		pylons.remove(closest);
		(*Random::element(pylons.vec()))->activate();
	}

	for (int i = (mainArena.top - 1) * width(); i < length(); i++) {
		const int32_t terr = mapAt(*this, i, "CavesBossLevel::activatePylon");
		if (terr == Terrain::INACTIVE_TRAP || terr == Terrain::WATER ||
		    terr == Terrain::CUSTOM_DECO) {
			// Java: GameScene.add(Blob.seed(i, 1, PylonEnergy.class)) --
			// Actor.add is the scheduler half; the blob sprite is unported.
			actors::Actor::add(actors::blobs::Blob::seed(
				i, 1, pylonEnergyClass("CavesBossLevel::activatePylon")));
		}
	}
}

// Java: public void eliminatePylon() (:411-426)
void CavesBossLevel::eliminatePylon() {
	if (customArenaVisuals != nullptr) {
		customArenaVisuals->updateState();
	}
	int pylonsRemaining = 0;
	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		if (isNamed(m.get(), kDM300Name)) {
			static_cast<actors::mobs::DM300&>(*m).loseSupercharge();
			// Java reads the sprite FIELD; Mob::sprite() hides it, so the
			// field is read base-qualified (the DM300.cpp pattern).
			PylonEnergy::energySourceSprite =
				static_cast<actors::Char&>(*m).sprite;
		} else if (isNamed(m.get(), kPylonName)) {
			pylonsRemaining++;
		}
	}
	const int finalPylonsRemaining =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 1 : 2;
	if (pylonsRemaining > finalPylonsRemaining) {
		const spd::Ref<actors::blobs::Blob> energy =
			blobs.get(pylonEnergyClass("CavesBossLevel::eliminatePylon"));
		if (energy == nullptr) {
			// Java: blobs.get(PylonEnergy.class) is null -> NPE.
			spd::throwJavaException(
				"NullPointerException",
				"CavesBossLevel::eliminatePylon(): no PylonEnergy blob is "
				"present");
		}
		energy->fullyClear();
	}
}

// ---------------------------------------------------------------------------
// Descriptive text (:428-474)
// ---------------------------------------------------------------------------

// Java: @Override public String tileName( int tile ) (:428-446)
spd::String CavesBossLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::GRASS:
		return messages::Messages::get(cavesLevelMessageClass(), "grass_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::WATER:
		return messages::Messages::get(cavesLevelMessageClass(), "water_name");
	case Terrain::STATUE:
		// city statues are used
		return messages::Messages::get(cityLevelMessageClass(), "statue_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc( int tile ) (:448-474)
spd::String CavesBossLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return Level::tileDesc(tile) + "\n\n" +
		       messages::Messages::get(cavesBossMessageClass(), "water_desc");
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "entrance_desc");
	case Terrain::EXIT:
		// city exit is used
		return messages::Messages::get(cityLevelMessageClass(), "exit_desc");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "high_grass_desc");
	case Terrain::WALL_DECO:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "wall_deco_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "bookshelf_desc");
	// city statues are used
	case Terrain::STATUE:
		return messages::Messages::get(cityLevelMessageClass(), "statue_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:196-205)
void CavesBossLevel::restoreFromBundle(spd::Bundle& bundle) {
	Level::restoreFromBundle(bundle);

	for (const spd::Ref<tiles::CustomTilemap>& c : customTiles) {
		if (c != nullptr &&
		    std::strcmp(c->javaClassName(), kArenaVisualsName) == 0) {
			// Java: `c instanceof ArenaVisuals` then a cast. With -fno-rtti the
			// exact class name is the identity (ArenaVisuals has no
			// subclasses).
			customArenaVisuals = std::static_pointer_cast<ArenaVisuals>(c);
		}
	}
}

// ---------------------------------------------------------------------------
// Nested CustomTilemap visuals (:652-886)
// ---------------------------------------------------------------------------

// Java's instance initializer (:654-656): texture = Assets.Environment.
// CAVES_BOSS.
CavesBossLevel::CityEntrance::CityEntrance() {
	// TODO(Assets): Assets.Environment.CAVES_BOSS is not ported, so the
	// texture stays null (CustomTilemap::create() then asserts, faithfully).
}

const char* CavesBossLevel::CityEntrance::javaClassName() const {
	return kCityEntranceName;
}

// Java: private static short[] entryWay (:658-670).
const std::array<int16_t, 55> CavesBossLevel::CityEntrance::entryWay = {{
	-1,  7,  7,  7, -1,
	-1,  1,  2,  3, -1,
	 8,  1,  2,  3, 12,
	16,  9, 10, 11, 20,
	16, 16, 22, 20, 20,
	16, 17, 18, 19, 20,
	16, 16, 18, 20, 20,
	16, 17, 18, 19, 20,
	16, 16, 18, 20, 20,
	16, 17, 18, 19, 20,
	24, 25, 26, 27, 28,
}};

// Java: @Override public Tilemap create() (:672-706)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
CavesBossLevel::CityEntrance::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture (see the
	// constructor); the call is kept so the refusal names the real site.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();

	const char* const where = "CavesBossLevel$CityEntrance::create";
	if (tileW < 0 || tileH < 0) {
		// Java: new int[tileW*tileH] throws NegativeArraySizeException.
		spd::throwJavaException("NegativeArraySizeException", "%s: %dx%d",
		                        where, tileW, tileH);
	}
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);
	int entryPos = 0;
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		// override the entryway
		if (i % tileW == tileW / 2 - 2) {
			// Java's post-increments are kept literally: i and entryPos are
			// distinct objects, so C++17 argument sequencing cannot change
			// the result.
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i, javaGet(entryWay, entryPos++, where), where);

			// otherwise check if we are on row 2 or 3, in which case we need
			// to override walls
		} else {
			if (i / tileW == 2) {
				javaSet(data, i, 13, where);
			} else if (i / tileW == 3) {
				// except on two columns specifically, where we have metal
				// structures
				if (i % tileW == 9 || i % tileW == 23) {
					javaSet(data, i, -1, where);
				} else {
					javaSet(data, i, 21, where);
				}
			} else {
				javaSet(data, i, -1, where);
			}
		}
	}

	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java's instance initializer (:712-714): texture = Assets.Environment.
// CAVES_BOSS.
CavesBossLevel::EntranceTerrain::EntranceTerrain() {
	// TODO(Assets): Assets.Environment.CAVES_BOSS is not ported (see
	// CityEntrance).
}

const char* CavesBossLevel::EntranceTerrain::javaClassName() const {
	return kEntranceTerrainName;
}

// Java: private static short[] entryWay (:716-728).
const std::array<int16_t, 55> CavesBossLevel::EntranceTerrain::entryWay = {{
	-1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1,
	 8, -1, -1, -1, 12,
	30, -1, -1, -1, 31,
	-1, -1, -1, -1, -1,
	-1, 17, -1, 19, -1,
	-1, -1, -1, -1, -1,
	-1, 17, -1, 19, -1,
	-1, -1, -1, -1, -1,
	-1, 17, -1, 19, -1,
	-1, -1, -1, -1, -1,
}};

// Java: @Override public Tilemap create() (:730-741)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
CavesBossLevel::EntranceTerrain::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();

	const char* const where = "CavesBossLevel$EntranceTerrain::create";
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException("NegativeArraySizeException", "%s: %dx%d",
		                        where, tileW, tileH);
	}
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);
	int entryPos = 0;
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		javaSet(data, i, javaGet(entryWay, entryPos++, where), where);
	}

	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:743-746).
// C++ SHADOW of CustomTilemap's non-virtual image(): a call through a
// CustomTilemap& still uses the base. Java returns null for every cell.
spd::Ref<spd::game::com::watabou::noosa::Image>
CavesBossLevel::EntranceTerrain::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

// Java's instance initializer (:751-753): texture = Assets.Environment.
// CAVES_BOSS.
CavesBossLevel::EntranceOverhang::EntranceOverhang() {
	// TODO(Assets): Assets.Environment.CAVES_BOSS is not ported (see
	// CityEntrance).
}

const char* CavesBossLevel::EntranceOverhang::javaClassName() const {
	return kEntranceOverhangName;
}

// Java: private static short[] entryWay (:755-767).
const std::array<int16_t, 55> CavesBossLevel::EntranceOverhang::entryWay = {{
	 0,  7,  7,  7,  4,
	 0, 15, 15, 15,  4,
	-1, 23, 23, 23, -1,
	-1, -1, -1, -1, -1,
	-1,  6, -1, 14, -1,
	-1, -1, -1, -1, -1,
	-1,  6, -1, 14, -1,
	-1, -1, -1, -1, -1,
	-1,  6, -1, 14, -1,
	-1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1,
}};

// Java: @Override public Tilemap create() (:769-789)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
CavesBossLevel::EntranceOverhang::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();

	const char* const where = "CavesBossLevel$EntranceOverhang::create";
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException("NegativeArraySizeException", "%s: %dx%d",
		                        where, tileW, tileH);
	}
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);
	int entryPos = 0;
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		// copy over this row of the entryway
		if (i % tileW == tileW / 2 - 2) {
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i++, javaGet(entryWay, entryPos++, where), where);
			javaSet(data, i, javaGet(entryWay, entryPos++, where), where);
		} else {
			javaSet(data, i, -1, where);
		}
	}

	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java's instance initializer (:795-797): texture = Assets.Environment.
// CAVES_BOSS.
CavesBossLevel::ArenaVisuals::ArenaVisuals() {
	// TODO(Assets): Assets.Environment.CAVES_BOSS is not ported (see
	// CityEntrance).
}

const char* CavesBossLevel::ArenaVisuals::javaClassName() const {
	return kArenaVisualsName;
}

// Java: @Override public Tilemap create() (:799-805)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
CavesBossLevel::ArenaVisuals::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	updateState();
	return v;
}

// Java: public void updateState() (:807-845)
void CavesBossLevel::ArenaVisuals::updateState() {
	if (vis == nullptr) {
		return;
	}

	const char* const where = "CavesBossLevel$ArenaVisuals::updateState";
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException("NegativeArraySizeException", "%s: %dx%d",
		                        where, tileW, tileH);
	}
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);
	Level& level = levelOrThrow(where);
	int j = level.width() * tileY;
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		if (mapAt(level, j, where) == Terrain::EMPTY_SP) {
			for (const int32_t k : pylonPositions) {
				if (k == j) {
					const actors::Char* const ch = actors::Actor::findChar(k);
					if (level.locked && !isNamed(ch, kPylonName)) {
						javaSet(data, i, 38, where);
					} else {
						javaSet(data, i, -1, where);
					}
				} else if (level.adjacent(k, j)) {
					const int w = level.width();
					javaSet(data, i,
					        54 + (j % w + 8 * (j / w)) -
					            (k % w + 8 * (k / w)),
					        where);
				}
			}
		} else if (mapAt(level, j, where) == Terrain::INACTIVE_TRAP) {
			javaSet(data, i, 37, where);
		} else if (gate.inside(level.cellToPoint(j))) {
			int idx = flagAt(level.solid, j, where) ? 40 : 32;
			javaSet(data, i++, idx++, where);
			javaSet(data, i++, idx++, where);
			javaSet(data, i++, idx++, where);
			javaSet(data, i++, idx++, where);
			javaSet(data, i, idx, where);
			j += 4;
		} else {
			javaSet(data, i, -1, where);
		}

		j++;
	}
	vis->map(data, tileW);
}

// Java: @Override public String name(int tileX, int tileY) (:847-857)
const char* CavesBossLevel::ArenaVisuals::name(int x, int y) {
	const int i = x + tileW * (y + tileY);
	Level& level = levelOrThrow("CavesBossLevel$ArenaVisuals::name");
	if (mapAt(level, i, "ArenaVisuals::name") == Terrain::INACTIVE_TRAP) {
		static const spd::String kText =
			messages::Messages::get(cavesBossMessageClass(), "wires_name");
		return kText.c_str();
	} else if (gate.inside(level.cellToPoint(i))) {
		static const spd::String kText =
			messages::Messages::get(cavesBossMessageClass(), "gate_name");
		return kText.c_str();
	}

	return CustomTilemap::name(x, y);
}

// Java: @Override public String desc(int tileX, int tileY) (:859-872)
const char* CavesBossLevel::ArenaVisuals::desc(int x, int y) {
	const int i = x + tileW * (y + tileY);
	Level& level = levelOrThrow("CavesBossLevel$ArenaVisuals::desc");
	if (mapAt(level, i, "ArenaVisuals::desc") == Terrain::INACTIVE_TRAP) {
		static const spd::String kText =
			messages::Messages::get(cavesBossMessageClass(), "wires_desc");
		return kText.c_str();
	} else if (gate.inside(level.cellToPoint(i))) {
		if (flagAt(level.solid, i, "ArenaVisuals::desc")) {
			static const spd::String kText =
				messages::Messages::get(cavesBossMessageClass(), "gate_desc");
			return kText.c_str();
		} else {
			static const spd::String kText = messages::Messages::get(
				cavesBossMessageClass(), "gate_desc_broken");
			return kText.c_str();
		}
	}

	return CustomTilemap::desc(x, y);
}

// Java: @Override public Image image(int tileX, int tileY) (:874-885).
// C++ SHADOW of CustomTilemap's non-virtual image().
spd::Ref<spd::game::com::watabou::noosa::Image>
CavesBossLevel::ArenaVisuals::image(int x, int y) {
	const int i = x + tileW * (y + tileY);
	Level& level = levelOrThrow("CavesBossLevel$ArenaVisuals::image");
	for (const int32_t k : pylonPositions) {
		if (level.distance(i, k) <= 1) {
			return nullptr;
		}
	}

	return CustomTilemap::image(x, y);
}

// ---------------------------------------------------------------------------
// Nested PylonEnergy blob (:888-987)
// ---------------------------------------------------------------------------

const char* CavesBossLevel::PylonEnergy::javaClassName() const {
	return kPylonEnergyName;
}

bool CavesBossLevel::PylonEnergy::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kPylonEnergyName) == 0 ||
	       actors::blobs::Blob::isInstanceOf(javaClassName);
}

// Java: @Override public void use( BlobEmitter emitter ) (:980-985)
void CavesBossLevel::PylonEnergy::use(effects::BlobEmitter* emitter) {
	actors::blobs::Blob::use(emitter);
	energySourceSprite = nullptr;
	// Java: emitter.pour(DIRECTED_SPARKS, 0.08f); -- the emitter and
	// SparkParticle are unported (effects.particles), and DIRECTED_SPARKS is
	// an Emitter.Factory. The base use() stores the emitter exactly like
	// Java's super.use().
}

// Java: @Override public String tileDesc() (:975-978)
spd::String CavesBossLevel::PylonEnergy::tileDesc() {
	return messages::Messages::get(cavesBossMessageClass(), "energy_desc");
}

// Java: @Override public void fullyClear() (:934-938)
void CavesBossLevel::PylonEnergy::fullyClear() {
	actors::blobs::Blob::fullyClear();
	energySourceSprite = nullptr;
}

// Java: @Override protected void evolve() (:890-932)
void CavesBossLevel::PylonEnergy::evolve() {
	// Linker anchors, not calls: these classes are only named as strings (or
	// through the prolong template) above.
	(void)kLinkElectricity;
	(void)kLinkHazardAssistTracker;

	levels::Level& level =
		levelOrThrow("CavesBossLevel$PylonEnergy::evolve");

	for (int32_t cell = 0; cell < level.length(); cell++) {
		if (level.insideMap(cell)) {
			blobSet(off, cell, blobAt(cur, cell, "PylonEnergy::evolve"),
			        "PylonEnergy::evolve");

			// instantly spreads to water cells
			if (blobAt(off, cell, "PylonEnergy::evolve") == 0 &&
			    flagAt(level.water, cell, "PylonEnergy::evolve")) {
				area.unionWith(cell % level.width(), cell / level.width());
				blobSet(off, cell,
				        wrapAdd(blobAt(off, cell, "PylonEnergy::evolve"), 1),
				        "PylonEnergy::evolve");
			}

			volume = wrapAdd(
				volume, blobAt(off, cell, "PylonEnergy::evolve"));

			if (blobAt(off, cell, "PylonEnergy::evolve") > 0) {
				actors::Char* const ch = actors::Actor::findChar(cell);
				if (ch != nullptr && !isNamed(ch, kDM300Name) &&
				    !ch->flying) {
					if (ch->asHero() == nullptr) {
						// `ch instanceof Mob`: Hero and Mob are the only
						// direct Char subclasses (the CorrosionTrap
						// convention); a test stand-in that is neither is
						// treated as a Mob, exactly like Level.cpp does.
						actors::buffs::Buff::prolong<
							traps::Trap::HazardAssistTracker>(
							refOf(ch), kHazardAssistTrackerName,
							traps::Trap::HazardAssistTracker::DURATION);
					}

					// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
					// -- unported SFX.
					ch->damage(Random::NormalIntRange(6, 12),
					           actors::Char::DamageSource(kElectricityName));

					// Java: ch.sprite.flash(); -- sprites are unported.
					if (ch->sprite != nullptr) {
						unportedMethod(
							"PylonEnergy::evolve()",
							"CharSprite::flash (CavesBossLevel.java:915)");
					}

					if (ch == Dungeon::heroChar()) {
						// Java: if (energySourceSprite != null &&
						//   energySourceSprite instanceof PylonSprite)
						//   Statistics.qualifiedForBossChallengeBadge = false;
						// PylonSprite is unported, so any non-null sprite
						// cannot be classified here.
						if (energySourceSprite != nullptr) {
							unportedMethod(
								"PylonEnergy::evolve()",
								"PylonSprite (CavesBossLevel.java:918-921)");
						}
						if (Statistics::bossScores.size() < 3) {
							spd::throwJavaException(
								"ArrayIndexOutOfBoundsException",
								"PylonEnergy::evolve(): bossScores length %d",
								static_cast<int>(
									Statistics::bossScores.size()));
						}
						Statistics::bossScores[2] -= 200;
						if (!ch->isAlive()) {
							// Java: Dungeon.fail(DM300.class);
							//   GLog.n(Messages.get(Electricity.class,
							//                       "ondeath"));
							unportedMethod(
								"PylonEnergy::evolve()",
								"Dungeon::fail and GLog (CavesBossLevel.java:"
								"924-925)");
						}
					}
				}
			}
		}
	}
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py). The names are
// LITERALS on purpose: the generator only recognises string-literal
// registrations. CavesBossLevel and CavesBossLevel$PylonEnergy are registered
// at the top of this file.
namespace {

const bool kRegisteredCityEntrance = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"CityEntrance",
	CavesBossLevel::CityEntrance);

const bool kRegisteredEntranceTerrain = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"EntranceTerrain",
	CavesBossLevel::EntranceTerrain);

const bool kRegisteredEntranceOverhang = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"EntranceOverhang",
	CavesBossLevel::EntranceOverhang);

const bool kRegisteredArenaVisuals = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"ArenaVisuals",
	CavesBossLevel::ArenaVisuals);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
