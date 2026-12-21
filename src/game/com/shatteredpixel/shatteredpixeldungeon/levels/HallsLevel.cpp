// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel (SPN v4.0.3).
// See HallsLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"

#include <array>
#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/HallsPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BlazingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CorrosionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CursingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisarmingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisintegrationTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DistortionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlashingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FrostTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GatewayTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrimTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/StormTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WarpingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WeakeningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::utils::Random;

namespace {

// Static-archive linkage anchors (SewerLevel.cpp's kLink* pattern): the trap
// classes are named by trapClasses() only through the save registry, so a
// static library would drop their translation units and SPD_REGISTER_CLASS
// initialisers. These never-invoked thunks supply the missing constructor
// references; the volatile reads in trapClass() keep them alive.
spd::Ref<traps::BlazingTrap> (*volatile const kLinkBlazingTrap)() = []() {
	return spd::makeRef<traps::BlazingTrap>();
};
spd::Ref<traps::CorrosionTrap> (*volatile const kLinkCorrosionTrap)() = []() {
	return spd::makeRef<traps::CorrosionTrap>();
};
spd::Ref<traps::CursingTrap> (*volatile const kLinkCursingTrap)() = []() {
	return spd::makeRef<traps::CursingTrap>();
};
spd::Ref<traps::DisarmingTrap> (*volatile const kLinkDisarmingTrap)() = []() {
	return spd::makeRef<traps::DisarmingTrap>();
};
spd::Ref<traps::DisintegrationTrap> (*volatile const kLinkDisintegrationTrap)() =
	[]() { return spd::makeRef<traps::DisintegrationTrap>(); };
spd::Ref<traps::DistortionTrap> (*volatile const kLinkDistortionTrap)() = []() {
	return spd::makeRef<traps::DistortionTrap>();
};
spd::Ref<traps::FlashingTrap> (*volatile const kLinkFlashingTrap)() = []() {
	return spd::makeRef<traps::FlashingTrap>();
};
spd::Ref<traps::FrostTrap> (*volatile const kLinkFrostTrap)() = []() {
	return spd::makeRef<traps::FrostTrap>();
};
spd::Ref<traps::GatewayTrap> (*volatile const kLinkGatewayTrap)() = []() {
	return spd::makeRef<traps::GatewayTrap>();
};
spd::Ref<traps::GeyserTrap> (*volatile const kLinkGeyserTrap)() = []() {
	return spd::makeRef<traps::GeyserTrap>();
};
spd::Ref<traps::GrimTrap> (*volatile const kLinkGrimTrap)() = []() {
	return spd::makeRef<traps::GrimTrap>();
};
spd::Ref<traps::GuardianTrap> (*volatile const kLinkGuardianTrap)() = []() {
	return spd::makeRef<traps::GuardianTrap>();
};
spd::Ref<traps::PitfallTrap> (*volatile const kLinkPitfallTrap)() = []() {
	return spd::makeRef<traps::PitfallTrap>();
};
spd::Ref<traps::RockfallTrap> (*volatile const kLinkRockfallTrap)() = []() {
	return spd::makeRef<traps::RockfallTrap>();
};
spd::Ref<traps::StormTrap> (*volatile const kLinkStormTrap)() = []() {
	return spd::makeRef<traps::StormTrap>();
};
spd::Ref<traps::SummoningTrap> (*volatile const kLinkSummoningTrap)() = []() {
	return spd::makeRef<traps::SummoningTrap>();
};
spd::Ref<traps::WarpingTrap> (*volatile const kLinkWarpingTrap)() = []() {
	return spd::makeRef<traps::WarpingTrap>();
};
spd::Ref<traps::WeakeningTrap> (*volatile const kLinkWeakeningTrap)() = []() {
	return spd::makeRef<traps::WeakeningTrap>();
};

// Java's Class literal in the trap tables; a missing registry entry is a port
// wiring bug, never game data.
const spd::Class* trapClass(const char* javaName) {
	(void)kLinkBlazingTrap;
	(void)kLinkCorrosionTrap;
	(void)kLinkCursingTrap;
	(void)kLinkDisarmingTrap;
	(void)kLinkDisintegrationTrap;
	(void)kLinkDistortionTrap;
	(void)kLinkFlashingTrap;
	(void)kLinkFrostTrap;
	(void)kLinkGatewayTrap;
	(void)kLinkGeyserTrap;
	(void)kLinkGrimTrap;
	(void)kLinkGuardianTrap;
	(void)kLinkPitfallTrap;
	(void)kLinkRockfallTrap;
	(void)kLinkStormTrap;
	(void)kLinkSummoningTrap;
	(void)kLinkWarpingTrap;
	(void)kLinkWeakeningTrap;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HallsLevel: trap class %s is not in the save registry", javaName);
	}
	return cls;
}

// Messages.get(HallsLevel.class, key): the class chain Java would walk on a
// miss (HallsLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* hallsLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kHallsLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel",
		&kRegularLevelClass};
	return &kHallsLevelClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel", HallsLevel);

}  // namespace

// Java: public static final String[] HALLS_TRACK_LIST (:72-75)
const std::array<const char*, 6> HallsLevel::HALLS_TRACK_LIST = {
	Assets::Music::HALLS_1, Assets::Music::HALLS_2, Assets::Music::HALLS_2,
	Assets::Music::HALLS_1, Assets::Music::HALLS_3, Assets::Music::HALLS_3};
// Java: public static final float[] HALLS_TRACK_CHANCES (:75)
const std::array<float, 6> HallsLevel::HALLS_TRACK_CHANCES = {
	1.0f, 1.0f, 0.5f, 0.25f, 1.0f, 0.5f};

// Java: the instance initializer (:64-70)
HallsLevel::HallsLevel() {
	// Java: viewDistance = Math.min( 26 - Dungeon.depth, viewDistance );
	// spd::Math::min is java.lang.Math.min (same overload set, no UB).
	viewDistance = spd::Math::min(26 - Dungeon::depth, viewDistance);
	color1 = 0x801500;
	color2 = 0xa68521;
}

const char* HallsLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel";
}

// Java: @Override public void playLevelMusic() (:78-85)
void HallsLevel::playLevelMusic() {
	if (Statistics::amuletObtained) {
		Music::instance().play(Assets::Music::HALLS_TENSE, true);
	} else {
		Music::instance().playTracks(
			HALLS_TRACK_LIST.data(), HALLS_TRACK_CHANCES.data(),
			static_cast<int>(HALLS_TRACK_LIST.size()), false);
	}
}

// Java: @Override protected ArrayList<Room> initRooms() (:87-94)
RegularLevel::RoomList HallsLevel::initRooms() {
	// unported: rooms.add(new DemonSpawnerRoom()) -- the spawner room is not
	// ported, so it cannot be appended. The base room list is returned
	// unchanged.
	return RegularLevel::initRooms();
}

// Java: @Override protected int standardRooms(boolean forceMax) (:96-101)
int HallsLevel::standardRooms(bool forceMax) {
	if (forceMax) return 9;
	// 8 to 9, average 8.33. Same single Random.chances draw as Java.
	return 8 + Random::chances(std::vector<float>{2.0f, 1.0f});
}

// Java: @Override protected int specialRooms(boolean forceMax) (:103-108)
int HallsLevel::specialRooms(bool forceMax) {
	if (forceMax) return 3;
	// 2 to 3, average 2.5.
	return 2 + Random::chances(std::vector<float>{1.0f, 1.0f});
}

// Java: @Override protected Painter painter() (:110-116)
spd::Ref<painters::Painter> HallsLevel::painter() {
	spd::Ref<painters::HallsPainter> p =
		spd::makeRef<painters::HallsPainter>();
	p->setWater(feeling == Feeling::WATER ? 0.70f : 0.15f, 6);
	p->setGrass(feeling == Feeling::GRASS ? 0.65f : 0.10f, 3);
	// nTraps() draws RNG exactly once here, like Java (RegularLevel::nTraps()).
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override public void create() (:118-123)
void HallsLevel::create() {
	// unported: Java first runs
	//   addItemToSpawn( new Torch() );
	//   addItemToSpawn( new Torch() );
	// Torch has no C++ port in this worktree, so nothing can be added to
	// itemsToSpawn. Level::create() is the same super.create() Java reaches
	// afterwards (RegularLevel does not override create()).
	Level::create();
}

// Java: @Override public String tilesTex() (:125-128)
const char* HallsLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_HALLS. nullptr is the base class's
	// safe value (Level::tilesTex()).
	return nullptr;
}

// Java: @Override public String waterTex() (:130-133)
const char* HallsLevel::waterTex() const {
	// unported: Assets.Environment.WATER_HALLS.
	return nullptr;
}

// Java: @Override protected Class<?>[] trapClasses() (:135-141)
std::vector<const spd::Class*> HallsLevel::trapClasses() {
	return {
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "FrostTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "StormTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "CorrosionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "BlazingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "DisintegrationTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "RockfallTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "FlashingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GuardianTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "WeakeningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "DisarmingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "SummoningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "WarpingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "CursingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GrimTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "PitfallTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "DistortionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GatewayTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GeyserTrap"),
	};
}

// Java: @Override protected float[] trapChances() (:143-149)
std::vector<float> HallsLevel::trapChances() {
	return {4.0f, 4.0f, 4.0f, 4.0f, 4.0f,
	        2.0f, 2.0f, 2.0f, 2.0f,
	        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: @Override public String tileName(int tile) (:151-169)
spd::String HallsLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_name");
	case Terrain::GRASS:
		return messages::Messages::get(hallsLevelMessageClass(), "grass_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:171-187)
spd::String HallsLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals() (:189-194), addHallsVisuals() (:196-202), Stream (:204-248) and
// FireParticle (:250-279) are not ported: VFX need the noosa emitter/particle
// layer (Group, PixelParticle, Blending, DungeonTilemap), and Level has no
// `visuals` Group yet (Level.h lists it as unported).

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
