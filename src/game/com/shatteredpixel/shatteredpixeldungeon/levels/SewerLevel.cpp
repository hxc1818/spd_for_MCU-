// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel (SPN v4.0.3).
// See SewerLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"

#include <array>
#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/SewerPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ConfusionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlockTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GatewayTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/OozeTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ShockingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ToxicTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SurfaceScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/watabou/noosa/Game.h"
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

const char* const kAmuletName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";

// Messages.get(hero, "leave"): Java's class chain Hero -> Char -> Object (the
// port has no Hero::messageClass; Hero.cpp builds the same chain).
const messages::MessageClass* heroMessageClass() {
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", nullptr};
	static const messages::MessageClass kHeroClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
		&kCharClass};
	return &kHeroClass;
}

// Java's SceneChangeCallback in activateTransition (:158-171): once the
// surface scene exists, validate the happy end, record the win and delete the
// run.
class SurfaceChangeCallback
    : public watabou::noosa::Game::SceneChangeCallback {
public:
	void beforeCreate() override {}
	void afterCreate() override {
		Badges::validateHappyEnd();
		Dungeon::win(spd::findClass(kAmuletName));
		Dungeon::deleteGame(GamesInProgress::curSlot, true);
		Badges::saveGlobal();
	}
};

// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern): the trap
// classes are named by trapClasses() only as strings, so a static library would
// drop their translation units and SPD_REGISTER_CLASS initialisers. These
// never-invoked thunks supply the missing constructor references; the volatile
// reads in trapClass() keep them alive.
spd::Ref<traps::AlarmTrap> (*volatile const kLinkAlarmTrap)() = []() {
	return spd::makeRef<traps::AlarmTrap>();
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
spd::Ref<traps::OozeTrap> (*volatile const kLinkOozeTrap)() = []() {
	return spd::makeRef<traps::OozeTrap>();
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
spd::Ref<traps::WornDartTrap> (*volatile const kLinkWornDartTrap)() = []() {
	return spd::makeRef<traps::WornDartTrap>();
};

// Java's Class literal in the trap tables; a missing registry entry is a port
// wiring bug, never game data.
const spd::Class* trapClass(const char* javaName) {
	(void)kLinkAlarmTrap;
	(void)kLinkChillingTrap;
	(void)kLinkConfusionTrap;
	(void)kLinkFlockTrap;
	(void)kLinkGatewayTrap;
	(void)kLinkOozeTrap;
	(void)kLinkShockingTrap;
	(void)kLinkSummoningTrap;
	(void)kLinkTeleportationTrap;
	(void)kLinkToxicTrap;
	(void)kLinkWornDartTrap;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SewerLevel: trap class %s is not in the save registry", javaName);
	}
	return cls;
}

// Messages.get(SewerLevel.class, key): the class chain Java would walk on a
// miss (SewerLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* sewerLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kSewerLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel",
		&kRegularLevelClass};
	return &kSewerLevelClass;
}

}  // namespace

// Java: public static final String[] SEWER_TRACK_LIST (:70-73)
const std::array<const char*, 6> SewerLevel::SEWER_TRACK_LIST = {
	Assets::Music::SEWERS_1, Assets::Music::SEWERS_2, Assets::Music::SEWERS_2,
	Assets::Music::SEWERS_1, Assets::Music::SEWERS_3, Assets::Music::SEWERS_3};
// Java: public static final float[] SEWER_TRACK_CHANCES (:73)
const std::array<float, 6> SewerLevel::SEWER_TRACK_CHANCES = {
	1.0f, 1.0f, 0.5f, 0.25f, 1.0f, 0.5f};

// Java: the instance initializer (:65-68)
SewerLevel::SewerLevel() {
	color1 = 0x48763c;
	color2 = 0x59994a;
}

const char* SewerLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel";
}

// Java: @Override public void playLevelMusic() (:75-85)
void SewerLevel::playLevelMusic() {
	if (actors::mobs::npcs::Ghost::Quest::active() ||
	    Statistics::amuletObtained) {
		if (Statistics::amuletObtained && Dungeon::depth == 1) {
			Music::instance().play(Assets::Music::THEME_FINALE, true);
		} else {
			Music::instance().play(Assets::Music::SEWERS_TENSE, true);
		}
	} else {
		Music::instance().playTracks(
			SEWER_TRACK_LIST.data(), SEWER_TRACK_CHANCES.data(),
			static_cast<int>(SEWER_TRACK_LIST.size()), false);
	}
}

// Java: @Override public String tilesTex() (:109-112)
const char* SewerLevel::tilesTex() const {
	return Assets::Environment::TILES_SEWERS;
}

// Java: @Override public String waterTex() (:114-117)
const char* SewerLevel::waterTex() const {
	return Assets::Environment::WATER_SEWERS;
}

// Java: @Override protected int standardRooms(boolean forceMax) (:87-92)
int SewerLevel::standardRooms(bool forceMax) {
	if (forceMax) return 6;
	// 4 to 6, average 5. Same single Random.chances draw as Java.
	return 4 + Random::chances(std::vector<float>{1.0f, 3.0f, 1.0f});
}

// Java: @Override protected int specialRooms(boolean forceMax) (:94-99)
int SewerLevel::specialRooms(bool forceMax) {
	if (forceMax) return 2;
	// 1 to 2, average 1.8.
	return 1 + Random::chances(std::vector<float>{1.0f, 4.0f});
}

// Java: @Override protected Painter painter() (:101-107)
spd::Ref<painters::Painter> SewerLevel::painter() {
	spd::Ref<painters::SewerPainter> p =
		spd::makeRef<painters::SewerPainter>();
	p->setWater(feeling == Feeling::WATER ? 0.85f : 0.30f, 5);
	p->setGrass(feeling == Feeling::GRASS ? 0.80f : 0.20f, 4);
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override protected Class<?>[] trapClasses() (:119-127)
std::vector<const spd::Class*> SewerLevel::trapClasses() {
	if (Dungeon::depth == 1) {
		return {trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		                  "WornDartTrap")};
	}
	return {
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ChillingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ShockingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ToxicTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "WornDartTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "AlarmTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "OozeTrap"),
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
	};
}

// Java: @Override protected float[] trapChances() (:129-137)
std::vector<float> SewerLevel::trapChances() {
	if (Dungeon::depth == 1) {
		return {1.0f};
	}
	return {4.0f, 4.0f, 4.0f, 4.0f, 2.0f, 2.0f,
	        1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: @Override protected void createMobs() (:139-143)
void SewerLevel::createMobs() {
	// unported: Ghost.Quest.spawn(this, roomExit) -- Ghost and its quest are
	// not ported. The base pass still runs (it stops at Level::createMob(),
	// whose stub names MobSpawner).
	RegularLevel::createMobs();
}

// Java: @Override public boolean activateTransition(Hero hero,
// LevelTransition transition) (:145-177)
bool SewerLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	if (transition->type == features::LevelTransition::Type::SURFACE) {
		if (!hero) {
			spd::throwJavaException(
				"NullPointerException",
				"SewerLevel::activateTransition: hero is null (Java NPEs at "
				"hero.belongings, SewerLevel.java:148)");
		}
		// Java: if (hero.belongings.getItem( Amulet.class ) == null) {
		//           Game.runOnRenderThread(... WndMessage ...);
		//           return false;
		//       } else { Statistics.ascended = true; Game.switchScene(
		//           SurfaceScene.class, callback); return true; } (:148-173)
		if (hero->belongings.getItem(kAmuletName) == nullptr) {
			// Game.runOnRenderThread runs inline in the single-threaded port.
			scenes::GameScene::show(spd::makeRef<windows::WndMessage>(
				messages::Messages::get(heroMessageClass(), "leave").str()));
			return false;
		}
		Statistics::ascended = true;
		static SurfaceChangeCallback callback;
		watabou::noosa::Game::switchScene(scenes::SurfaceScene::createScene,
		                                  &callback);
		return true;
	}
	return Level::activateTransition(hero, transition);
}

// Java: @Override public void buildFlagMaps() (:186-194)
void SewerLevel::buildFlagMaps() {
	Level::buildFlagMaps();
	for (int i = 0; i < length(); i++) {
		const int32_t tile = map[static_cast<size_t>(i)];
		if (tile == Terrain::REGION_DECO || tile == Terrain::REGION_DECO_ALT) {
			flamable[static_cast<size_t>(i)] = 1;
		}
	}
}

// Java: @Override public void destroy(int pos) (:196-208)
void SewerLevel::destroy(int pos) {
	if (pos < 0 || pos >= length()) {
		// Java reads map[pos] first and would throw AIOOBE.
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SewerLevel::destroy(%d): length %d", pos,
		                        length());
	}
	// if we're burning sewer barrels
	const int32_t terr = map[static_cast<size_t>(pos)];
	if (terr == Terrain::REGION_DECO) {
		Level::set(pos, Terrain::WATER);
		// unported: Splash.at(pos, 0xFF507B5D, 10) -- effects are not ported.
	} else if (terr == Terrain::REGION_DECO_ALT) {
		Level::set(pos, Terrain::EMPTY_SP);
		// unported: Splash.at(pos, 0xFF507B5D, 10) -- effects are not ported.
	}
	Level::destroy(pos);
}

// Java: @Override public String tileName(int tile) (:218-229)
spd::String SewerLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(sewerLevelMessageClass(), "water_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(sewerLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:231-244)
spd::String SewerLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(sewerLevelMessageClass(),
		                               "empty_deco_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(sewerLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(sewerLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals() (:179-184), addSewerVisuals() (:210-216), Sink (:246-286) and
// WaterParticle (:288-310) are not ported: VFX need the noosa emitter/particle
// layer, and Level has no `visuals` Group yet (Level.h lists it as unported).

// Hand registration: the generated registry drops SewerLevel's unported stub
// once it sees this literal (tools/gen_class_registry.py). The class is also
// referenced by Dungeon's level table through its registry name, so
// Dungeon.cpp carries a link anchor for this TU.
namespace {
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel",
	SewerLevel);
}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
