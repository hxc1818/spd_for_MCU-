// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel (SPN v4.0.3).
// See CavesLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CavesPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BurningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ConfusionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CorrosionTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FrostTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GatewayTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrippingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PoisonDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/StormTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WarpingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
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
spd::Ref<traps::BurningTrap> (*volatile const kLinkBurningTrap)() = []() {
	return spd::makeRef<traps::BurningTrap>();
};
spd::Ref<traps::ConfusionTrap> (*volatile const kLinkConfusionTrap)() = []() {
	return spd::makeRef<traps::ConfusionTrap>();
};
spd::Ref<traps::CorrosionTrap> (*volatile const kLinkCorrosionTrap)() = []() {
	return spd::makeRef<traps::CorrosionTrap>();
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
spd::Ref<traps::GrippingTrap> (*volatile const kLinkGrippingTrap)() = []() {
	return spd::makeRef<traps::GrippingTrap>();
};
spd::Ref<traps::GuardianTrap> (*volatile const kLinkGuardianTrap)() = []() {
	return spd::makeRef<traps::GuardianTrap>();
};
spd::Ref<traps::PitfallTrap> (*volatile const kLinkPitfallTrap)() = []() {
	return spd::makeRef<traps::PitfallTrap>();
};
spd::Ref<traps::PoisonDartTrap> (*volatile const kLinkPoisonDartTrap)() = []() {
	return spd::makeRef<traps::PoisonDartTrap>();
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

// Java's Class literal in the trap tables; a missing registry entry is a port
// wiring bug, never game data.
const spd::Class* trapClass(const char* javaName) {
	(void)kLinkBurningTrap;
	(void)kLinkConfusionTrap;
	(void)kLinkCorrosionTrap;
	(void)kLinkFrostTrap;
	(void)kLinkGatewayTrap;
	(void)kLinkGeyserTrap;
	(void)kLinkGrippingTrap;
	(void)kLinkGuardianTrap;
	(void)kLinkPitfallTrap;
	(void)kLinkPoisonDartTrap;
	(void)kLinkRockfallTrap;
	(void)kLinkStormTrap;
	(void)kLinkSummoningTrap;
	(void)kLinkWarpingTrap;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CavesLevel: trap class %s is not in the save registry", javaName);
	}
	return cls;
}

// Messages.get(CavesLevel.class, key): the class chain Java would walk on a
// miss (CavesLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* cavesLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCavesLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel",
		&kRegularLevelClass};
	return &kCavesLevelClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel", CavesLevel);

}  // namespace

// Java: public static final String[] CAVES_TRACK_LIST (:75-78)
const std::array<const char*, 6> CavesLevel::CAVES_TRACK_LIST = {
	Assets::Music::CAVES_1, Assets::Music::CAVES_2, Assets::Music::CAVES_2,
	Assets::Music::CAVES_1, Assets::Music::CAVES_3, Assets::Music::CAVES_3};
// Java: public static final float[] CAVES_TRACK_CHANCES (:78)
const std::array<float, 6> CavesLevel::CAVES_TRACK_CHANCES = {
	1.0f, 1.0f, 0.5f, 0.25f, 1.0f, 0.5f};

// Java: the instance initializer (:70-73)
CavesLevel::CavesLevel() {
	color1 = 0x534f3e;
	color2 = 0xb9d661;
}

const char* CavesLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel";
}

// Java: @Override public void playLevelMusic() (:80-87)
void CavesLevel::playLevelMusic() {
	if (Statistics::amuletObtained) {
		Music::instance().play(Assets::Music::CAVES_TENSE, true);
	} else {
		Music::instance().playTracks(
			CAVES_TRACK_LIST.data(), CAVES_TRACK_CHANCES.data(),
			static_cast<int>(CAVES_TRACK_LIST.size()), false);
	}
}

// Java: @Override protected ArrayList<Room> initRooms() (:89-92)
RegularLevel::RoomList CavesLevel::initRooms() {
	// unported: Blacksmith.Quest.spawn(super.initRooms()) -- the Blacksmith NPC
	// and its quest are not ported, so the extra quest room cannot be spawned.
	// The base room list is returned unchanged.
	return RegularLevel::initRooms();
}

// Java: @Override protected int standardRooms(boolean forceMax) (:94-99)
int CavesLevel::standardRooms(bool forceMax) {
	if (forceMax) return 7;
	// 6 to 7, average 6.333. Same single Random.chances draw as Java.
	return 6 + Random::chances(std::vector<float>{2.0f, 1.0f});
}

// Java: @Override protected int specialRooms(boolean forceMax) (:101-106)
int CavesLevel::specialRooms(bool forceMax) {
	if (forceMax) return 3;
	// 2 to 3, average 2.2.
	return 2 + Random::chances(std::vector<float>{4.0f, 1.0f});
}

// Java: @Override protected Painter painter() (:108-114)
spd::Ref<painters::Painter> CavesLevel::painter() {
	spd::Ref<painters::CavesPainter> p =
		spd::makeRef<painters::CavesPainter>();
	p->setWater(feeling == Feeling::WATER ? 0.85f : 0.30f, 6);
	p->setGrass(feeling == Feeling::GRASS ? 0.65f : 0.15f, 3);
	// nTraps() draws RNG exactly once here, like Java (RegularLevel::nTraps()).
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override public boolean activateTransition(Hero,
// LevelTransition transition) (:116-165)
bool CavesLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	if (transition->type == features::LevelTransition::Type::BRANCH_EXIT) {
		if (scenes::GameScene::scene == nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"CavesLevel::activateTransition(BRANCH_EXIT) is not "
				"implemented yet: it needs Blacksmith.Quest, the Blacksmith "
				"NPC, Pickaxe and the GameScene window UI, which are not "
				"ported");
		}
		using actors::mobs::npcs::Blacksmith;
		if (!Blacksmith::Quest::given() || Blacksmith::Quest::completed() ||
		    !Blacksmith::Quest::started()) {
			static const char* const kBlacksmithName =
				"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
				"Blacksmith";
			static const char* const kPickaxeName =
				"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
			static const messages::MessageClass kBlacksmithMsg{kBlacksmithName,
			                                                   nullptr};
			bool foundSmith = false;
			for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
				actors::Char* const c = a != nullptr ? a->asChar() : nullptr;
				if (c != nullptr &&
				    std::strcmp(c->javaClassName(), kBlacksmithName) == 0) {
					foundSmith = true;
					break;
				}
			}
			if (!foundSmith || !Blacksmith::Quest::given() ||
			    Blacksmith::Quest::completed()) {
				utils::GLog::w(
					messages::Messages::get(&kBlacksmithMsg,
					                        "entrance_blocked"));
			} else if (hero == nullptr ||
			           hero->belongings.getItem(kPickaxeName) == nullptr) {
				scenes::GameScene::show(
					spd::makeRef<windows::WndTitledMessage>(
						spd::makeRef<actors::sprites::BlacksmithSprite>(),
						messages::Messages::titleCase(
							messages::Messages::get(&kBlacksmithMsg, "name"))
							.str(),
						messages::Messages::get(&kBlacksmithMsg, "lost_pick")
							.str()));
			} else {
				class MineEnterOptions : public windows::WndOptions {
				public:
					MineEnterOptions(
						CavesLevel* lvl,
						spd::Ref<actors::hero::Hero> h,
						spd::Ref<features::LevelTransition> tr,
						const std::string& title,
						const std::string& message,
						const std::vector<std::string>& opts)
					    : WndOptions(
					          spd::makeRef<actors::sprites::BlacksmithSprite>(),
					          title, message, opts),
					      lvl_(lvl),
					      hero_(std::move(h)),
					      tr_(std::move(tr)) {}

				protected:
					void onSelect(int index) override {
						if (index == 0 && lvl_ != nullptr) {
							Blacksmith::Quest::start();
							lvl_->Level::activateTransition(hero_, tr_);
						}
					}

				private:
					CavesLevel* lvl_;
					spd::Ref<actors::hero::Hero> hero_;
					spd::Ref<features::LevelTransition> tr_;
				};
				scenes::GameScene::show(spd::makeRef<MineEnterOptions>(
					this, hero, transition,
					messages::Messages::titleCase(
						messages::Messages::get(&kBlacksmithMsg, "name"))
						.str(),
					messages::Messages::get(&kBlacksmithMsg,
					                        "quest_start_prompt")
						.str(),
					std::vector<std::string>{
						messages::Messages::get(&kBlacksmithMsg, "enter_yes")
							.str(),
						messages::Messages::get(&kBlacksmithMsg, "enter_no")
							.str()}));
			}
			return false;
		}
	}
	return Level::activateTransition(hero, transition);
}

// Java: @Override public String tilesTex() (:167-170)
const char* CavesLevel::tilesTex() const {
	return Assets::Environment::TILES_CAVES;
}

// Java: @Override public String waterTex() (:172-175)
const char* CavesLevel::waterTex() const {
	return Assets::Environment::WATER_CAVES;
}

// Java: @Override protected Class<?>[] trapClasses() (:177-183)
std::vector<const spd::Class*> CavesLevel::trapClasses() {
	return {
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "BurningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "PoisonDartTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "FrostTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "StormTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "CorrosionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GrippingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "RockfallTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GuardianTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "ConfusionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "SummoningTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "WarpingTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "PitfallTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GatewayTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GeyserTrap"),
	};
}

// Java: @Override protected float[] trapChances() (:185-191)
std::vector<float> CavesLevel::trapChances() {
	return {4.0f, 4.0f, 4.0f, 4.0f, 4.0f,
	        2.0f, 2.0f, 2.0f,
	        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: @Override public String tileName(int tile) (:193-208)
spd::String CavesLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::GRASS:
		return messages::Messages::get(cavesLevelMessageClass(), "grass_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::WATER:
		return messages::Messages::get(cavesLevelMessageClass(), "water_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:210-230)
spd::String CavesLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "entrance_desc");
	case Terrain::EXIT:
		return messages::Messages::get(cavesLevelMessageClass(), "exit_desc");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "high_grass_desc");
	case Terrain::WALL_DECO:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "wall_deco_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cavesLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals() (:232-237), addCavesVisuals() (:239-249), Vein (:251-305) and
// Sparkle (:307-325) are not ported: VFX need the noosa emitter/particle layer
// (PixelParticle, Group, DungeonTilemap), and Level has no `visuals` Group yet
// (Level.h lists it as unported).

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
