// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel (SPN v4.0.3).
// See PrisonLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"

#include <array>
#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Wandmaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/PrisonPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BurningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ConfusionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlockTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GatewayTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrippingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/OozeTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PoisonDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ShockingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ToxicTrap.h"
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
spd::Ref<traps::AlarmTrap> (*volatile const kLinkAlarmTrap)() = []() {
	return spd::makeRef<traps::AlarmTrap>();
};
spd::Ref<traps::BurningTrap> (*volatile const kLinkBurningTrap)() = []() {
	return spd::makeRef<traps::BurningTrap>();
};
spd::Ref<traps::ChillingTrap> (*volatile const kLinkChillingTrap)() = []() {
	return spd::makeRef<traps::ChillingTrap>();
};
spd::Ref<traps::ConfusionTrap> (*volatile const kLinkConfusionTrap)() = []() {
	return spd::makeRef<traps::ConfusionTrap>();
};
spd::Ref<traps::FlockTrap> (*volatile const kLinkFlockTrap)() = []() {
	return spd::makeRef<traps::FlockTrap>();
};
spd::Ref<traps::GatewayTrap> (*volatile const kLinkGatewayTrap)() = []() {
	return spd::makeRef<traps::GatewayTrap>();
};
spd::Ref<traps::GeyserTrap> (*volatile const kLinkGeyserTrap)() = []() {
	return spd::makeRef<traps::GeyserTrap>();
};
spd::Ref<traps::GrippingTrap> (*volatile const kLinkGrippingTrap)() = []() {
	return spd::makeRef<traps::GrippingTrap>();
};
spd::Ref<traps::OozeTrap> (*volatile const kLinkOozeTrap)() = []() {
	return spd::makeRef<traps::OozeTrap>();
};
spd::Ref<traps::PoisonDartTrap> (*volatile const kLinkPoisonDartTrap)() = []() {
	return spd::makeRef<traps::PoisonDartTrap>();
};
spd::Ref<traps::ShockingTrap> (*volatile const kLinkShockingTrap)() = []() {
	return spd::makeRef<traps::ShockingTrap>();
};
spd::Ref<traps::SummoningTrap> (*volatile const kLinkSummoningTrap)() = []() {
	return spd::makeRef<traps::SummoningTrap>();
};
spd::Ref<traps::TeleportationTrap> (*volatile const kLinkTeleportationTrap)() =
	[]() { return spd::makeRef<traps::TeleportationTrap>(); };
spd::Ref<traps::ToxicTrap> (*volatile const kLinkToxicTrap)() = []() {
	return spd::makeRef<traps::ToxicTrap>();
};

// Java's Class literal in the trap tables; a missing registry entry is a port
// wiring bug, never game data.
const spd::Class* trapClass(const char* javaName) {
	(void)kLinkAlarmTrap;
	(void)kLinkBurningTrap;
	(void)kLinkChillingTrap;
	(void)kLinkConfusionTrap;
	(void)kLinkFlockTrap;
	(void)kLinkGatewayTrap;
	(void)kLinkGeyserTrap;
	(void)kLinkGrippingTrap;
	(void)kLinkOozeTrap;
	(void)kLinkPoisonDartTrap;
	(void)kLinkShockingTrap;
	(void)kLinkSummoningTrap;
	(void)kLinkTeleportationTrap;
	(void)kLinkToxicTrap;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PrisonLevel: trap class %s is not in the save registry", javaName);
	}
	return cls;
}

// Messages.get(PrisonLevel.class, key): the class chain Java would walk on a
// miss (PrisonLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* prisonLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kPrisonLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel",
		&kRegularLevelClass};
	return &kPrisonLevelClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel", PrisonLevel);

// Java: updateWandmakerQuestMusic()'s anonymous Callback (:160-171) that
// replays the level music once the 1s fade-out completes.
class ReplayLevelMusicCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override {
		if (Dungeon::level != nullptr) {
			Dungeon::level->playLevelMusic();
		}
	}
};

}  // namespace

// Java: public static final String[] PRISON_TRACK_LIST (:68-71)
const std::array<const char*, 6> PrisonLevel::PRISON_TRACK_LIST = {
	Assets::Music::PRISON_1, Assets::Music::PRISON_2, Assets::Music::PRISON_2,
	Assets::Music::PRISON_1, Assets::Music::PRISON_3, Assets::Music::PRISON_3};
// Java: public static final float[] PRISON_TRACK_CHANCES (:71)
const std::array<float, 6> PrisonLevel::PRISON_TRACK_CHANCES = {
	1.0f, 1.0f, 0.5f, 0.25f, 1.0f, 0.5f};

// Java: the instance initializer (:63-66)
PrisonLevel::PrisonLevel() {
	color1 = 0x6a723d;
	color2 = 0x88924c;
}

const char* PrisonLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel";
}

// Java: @Override public void playLevelMusic() (:73-81)
void PrisonLevel::playLevelMusic() {
	if (actors::mobs::npcs::Wandmaker::Quest::active() ||
	    Statistics::amuletObtained) {
		Music::instance().play(Assets::Music::PRISON_TENSE, true);
	} else {
		Music::instance().playTracks(
			PRISON_TRACK_LIST.data(), PRISON_TRACK_CHANCES.data(),
			static_cast<int>(PRISON_TRACK_LIST.size()), false);
	}
	wandmakerQuestWasActive = actors::mobs::npcs::Wandmaker::Quest::active();
}

// Java: @Override protected ArrayList<Room> initRooms() (:83-86)
RegularLevel::RoomList PrisonLevel::initRooms() {
	// unported: Wandmaker.Quest.spawnRoom(super.initRooms()) -- Wandmaker and
	// its quest are not ported, so the extra quest room cannot be spawned. The
	// base room list is returned unchanged.
	return RegularLevel::initRooms();
}

// Java: @Override protected void createMobs() (:88-92)
void PrisonLevel::createMobs() {
	// unported: Wandmaker.Quest.spawnWandmaker(this, roomEntrance) -- the
	// Wandmaker NPC and its quest are not ported.
	//
	// TODO(Wave 18A): the prison mob table is not ported either. Java's
	// MobSpawner rotation for this region names Skeleton, Thief, DM100 and
	// Guard (plus region variants such as Swarm/Necromancer); none of those
	// has a C++ port in this worktree (only Albino, Crab, Gnoll, Rat, Slime,
	// Snake and Swarm exist). Level::createMob() is a loud stub naming the
	// missing MobSpawner/Mob dependency, and the mobsToSpawn rotation it
	// consumes is the seam Wave 18A fills.
	RegularLevel::createMobs();
}

// Java: @Override protected int standardRooms(boolean forceMax) (:94-99)
int PrisonLevel::standardRooms(bool forceMax) {
	if (forceMax) return 6;
	// 5 to 6, average 5.5. Same single Random.chances draw as Java.
	return 5 + Random::chances(std::vector<float>{1.0f, 1.0f});
}

// Java: @Override protected int specialRooms(boolean forceMax) (:101-106)
int PrisonLevel::specialRooms(bool forceMax) {
	if (forceMax) return 3;
	// 1 to 3, average 2.0.
	return 1 + Random::chances(std::vector<float>{1.0f, 3.0f, 1.0f});
}

// Java: @Override protected Painter painter() (:108-114)
spd::Ref<painters::Painter> PrisonLevel::painter() {
	spd::Ref<painters::PrisonPainter> p =
		spd::makeRef<painters::PrisonPainter>();
	p->setWater(feeling == Feeling::WATER ? 0.90f : 0.30f, 4);
	p->setGrass(feeling == Feeling::GRASS ? 0.80f : 0.20f, 3);
	// nTraps() draws RNG exactly once here, like Java (RegularLevel::nTraps()).
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override public String tilesTex() (:116-119)
const char* PrisonLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_PRISON. nullptr is the base class's
	// safe value (Level::tilesTex()).
	return nullptr;
}

// Java: @Override public String waterTex() (:121-124)
const char* PrisonLevel::waterTex() const {
	// unported: Assets.Environment.WATER_PRISON.
	return nullptr;
}

// Java: @Override protected Class<?>[] trapClasses() (:126-132)
std::vector<const spd::Class*> PrisonLevel::trapClasses() {
	return {
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ChillingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ShockingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ToxicTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "BurningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "PoisonDartTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "AlarmTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "OozeTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GrippingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ConfusionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "FlockTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "SummoningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "TeleportationTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GatewayTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GeyserTrap"),
	};
}

// Java: @Override protected float[] trapChances() (:134-140)
std::vector<float> PrisonLevel::trapChances() {
	return {4.0f, 4.0f, 4.0f, 4.0f, 4.0f,
	        2.0f, 2.0f, 2.0f,
	        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: @Override public void occupyCell(Char ch) (:142-148)
//
// NOTE: Level::occupyCell() is not virtual in the port (Level.h), so this
// hides it instead of overriding it and is only reachable through a
// PrisonLevel&. Making the base method virtual is a shared change this worker
// must not make; it is reported instead.
void PrisonLevel::occupyCell(actors::Char& ch) {
	Level::occupyCell(ch);
	// Java: if (ch == Dungeon.hero) updateWandmakerQuestMusic();
	// Dungeon::heroChar() is the port's Char-level view of Dungeon.hero.
	if (actors::Char* const hero = Dungeon::heroChar();
	    hero != nullptr && &ch == hero) {
		updateWandmakerQuestMusic();
	}
}

// Java: public void updateWandmakerQuestMusic() (:152-174)
void PrisonLevel::updateWandmakerQuestMusic() {
	// Java caches Wandmaker.Quest.active() in wandmakerQuestWasActive and,
	// when it flips, fades the music out on the render thread and replays the
	// level music. The port has no render thread, so the fade/replay runs
	// inline, like its other render-thread callbacks.
	const bool active = actors::mobs::npcs::Wandmaker::Quest::active();
	if (wandmakerQuestWasActive != active) {
		wandmakerQuestWasActive = active;
		Music::instance().fadeOut(1.0f,
		                          spd::makeRef<ReplayLevelMusicCallback>());
	}
}

// Java: @Override public String tileName(int tile) (:176-188)
spd::String PrisonLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(prisonLevelMessageClass(), "water_name");
	case Terrain::REGION_DECO:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_name");
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_alt_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:190-204)
spd::String PrisonLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "empty_deco_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_desc");
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(prisonLevelMessageClass(),
		                               "region_deco_alt_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals() (:206-211), addPrisonVisuals() (:213-223) and Torch (:225-248)
// are not ported: VFX need the noosa emitter/particle layer (FlameParticle,
// WindParticle, Halo, Group), and Level has no `visuals` Group yet (Level.h
// lists it as unported).

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
