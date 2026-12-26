// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel (SPN v4.0.3).
// See CityLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"

#include <array>
#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/StormTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WarpingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WeakeningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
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
			"CityLevel: trap class %s is not in the save registry", javaName);
	}
	return cls;
}

// Messages.get(CityLevel.class, key): the class chain Java would walk on a
// miss (CityLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* cityLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCityLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel",
		&kRegularLevelClass};
	return &kCityLevelClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel", CityLevel);

}  // namespace

// Java: public static final String[] CITY_TRACK_LIST (:78-81)
const std::array<const char*, 6> CityLevel::CITY_TRACK_LIST = {
	Assets::Music::CITY_1, Assets::Music::CITY_2, Assets::Music::CITY_2,
	Assets::Music::CITY_1, Assets::Music::CITY_3, Assets::Music::CITY_3};
// Java: public static final float[] CITY_TRACK_CHANCES (:81)
const std::array<float, 6> CityLevel::CITY_TRACK_CHANCES = {
	1.0f, 1.0f, 0.5f, 0.25f, 1.0f, 0.5f};

// Java: the instance initializer (:73-76)
CityLevel::CityLevel() {
	color1 = 0x4b6636;
	color2 = 0xf2f2f2;
}

const char* CityLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel";
}

// Java: @Override public void playLevelMusic() (:83-90)
void CityLevel::playLevelMusic() {
	if (Statistics::amuletObtained) {
		Music::instance().play(Assets::Music::CITY_TENSE, true);
	} else {
		Music::instance().playTracks(
			CITY_TRACK_LIST.data(), CITY_TRACK_CHANCES.data(),
			static_cast<int>(CITY_TRACK_LIST.size()), false);
	}
}

// Java: @Override protected ArrayList<Room> initRooms() (:191-194)
RegularLevel::RoomList CityLevel::initRooms() {
	// unported: Imp.Quest.spawn(super.initRooms()) -- the Imp NPC and its
	// quest are not ported, so the extra quest room cannot be spawned. The
	// base room list is returned unchanged.
	return RegularLevel::initRooms();
}

// Java: @Override protected int standardRooms(boolean forceMax) (:92-97)
int CityLevel::standardRooms(bool forceMax) {
	if (forceMax) return 8;
	// 6 to 8, average 7. Same single Random.chances draw as Java.
	return 6 + Random::chances(std::vector<float>{1.0f, 3.0f, 1.0f});
}

// Java: @Override protected int specialRooms(boolean forceMax) (:99-104)
int CityLevel::specialRooms(bool forceMax) {
	if (forceMax) return 3;
	// 2 to 3, average 2.33.
	return 2 + Random::chances(std::vector<float>{2.0f, 1.0f});
}

// Java: @Override public String tilesTex() (:106-109)
const char* CityLevel::tilesTex() const {
	return Assets::Environment::TILES_CITY;
}

// Java: @Override public String waterTex() (:111-114)
const char* CityLevel::waterTex() const {
	return Assets::Environment::WATER_CITY;
}

// Java: @Override protected Painter painter() (:116-122)
spd::Ref<painters::Painter> CityLevel::painter() {
	spd::Ref<painters::CityPainter> p = spd::makeRef<painters::CityPainter>();
	p->setWater(feeling == Feeling::WATER ? 0.90f : 0.30f, 4);
	p->setGrass(feeling == Feeling::GRASS ? 0.80f : 0.20f, 3);
	// nTraps() draws RNG exactly once here, like Java (RegularLevel::nTraps()).
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override protected Class<?>[] trapClasses() (:124-130)
std::vector<const spd::Class*> CityLevel::trapClasses() {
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
		          "PitfallTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "DistortionTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GatewayTrap"),
		trapClass("com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		          "GeyserTrap"),
	};
}

// Java: @Override protected float[] trapChances() (:132-138)
std::vector<float> CityLevel::trapChances() {
	return {4.0f, 4.0f, 4.0f, 4.0f, 4.0f,
	        2.0f, 2.0f, 2.0f, 2.0f,
	        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: @Override public boolean activateTransition(Hero,
// LevelTransition transition) (:140-189)
bool CityLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	if (transition->type == features::LevelTransition::Type::BRANCH_EXIT) {
		if (scenes::GameScene::scene == nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"CityLevel::activateTransition(BRANCH_EXIT) requires an "
				"active GameScene");
		}
		static const char* const kAscensionChallenge =
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"AscensionChallenge";
		static const char* const kLostInventory =
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"LostInventory";
		static const char* const kEscapeCrystal =
			"com.shatteredpixel.shatteredpixeldungeon.items.quest."
			"EscapeCrystal";
		static const messages::MessageClass kObjectMsg{"java.lang.Object",
		                                               nullptr};
		static const messages::MessageClass kActorMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
			&kObjectMsg};
		static const messages::MessageClass kCharMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
			&kActorMsg};
		static const messages::MessageClass kMobMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
			&kCharMsg};
		static const messages::MessageClass kNpcMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
			&kMobMsg};
		static const messages::MessageClass kImpMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp",
			&kNpcMsg};

		if (actors::mobs::npcs::Imp::Quest::isOld() ||
		    actors::mobs::npcs::Imp::Quest::isCompleted() ||
		    !actors::mobs::npcs::Imp::Quest::given() ||
		    (hero != nullptr && (hero->buff(kAscensionChallenge) != nullptr ||
		                         hero->buff(kLostInventory) != nullptr))) {
			return false;
		}

		class VaultEnterOptions : public windows::WndOptions {
		public:
			VaultEnterOptions(CityLevel* lvl,
			                  spd::Ref<actors::hero::Hero> h,
			                  spd::Ref<features::LevelTransition> tr,
			                  const std::string& title,
			                  const std::string& message,
			                  const std::vector<std::string>& opts)
			    : WndOptions(spd::makeRef<actors::sprites::ImpSprite>(), title,
			                 message, opts),
			      lvl_(lvl),
			      hero_(std::move(h)),
			      tr_(std::move(tr)) {}

		protected:
			void onSelect(int index) override {
				if (index != 0 || lvl_ == nullptr || !hero_ || !Dungeon::hero) {
					return;
				}
				// Java: Dungeon.hero.live(); hero.HP = hero.HT;
				Dungeon::hero->live();
				hero_->HP = hero_->HT;

				spd::Ref<items::Item> existing =
					hero_->belongings.getItem(kEscapeCrystal);
				spd::Ref<items::quest::EscapeCrystal> crystal;
				if (existing == nullptr) {
					crystal = spd::makeRef<items::quest::EscapeCrystal>();
				} else {
					crystal = std::static_pointer_cast<
						items::quest::EscapeCrystal>(existing);
					crystal->detachAll(&Dungeon::hero->belongings.backpack);
				}
				if (!crystal->storedItems.has_value()) {
					crystal->storeHeroBelongings(*Dungeon::hero);
				}
				crystal->collect();
				hero_->belongings.armor_ =
					spd::makeRef<items::armor::ClothArmor>();
				hero_->belongings.armor_->identify(true);
				hero_->updateHT(false);
				lvl_->Level::activateTransition(hero_, tr_);
			}

		private:
			CityLevel* lvl_;
			spd::Ref<actors::hero::Hero> hero_;
			spd::Ref<features::LevelTransition> tr_;
		};

		scenes::GameScene::show(spd::makeRef<VaultEnterOptions>(
			this, hero, transition,
			messages::Messages::titleCase(
				messages::Messages::get(&kImpMsg, "name"))
				.str(),
			messages::Messages::get(&kImpMsg, "enter_text").str(),
			std::vector<std::string>{
				messages::Messages::get(&kImpMsg, "enter_yes").str(),
				messages::Messages::get(&kImpMsg, "enter_no").str()}));
		return false;
	}
	return Level::activateTransition(hero, transition);
}

// Java: @Override public String tileName(int tile) (:196-209)
spd::String CityLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(cityLevelMessageClass(), "water_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:211-233)
spd::String CityLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "entrance_desc");
	case Terrain::EXIT:
		return messages::Messages::get(cityLevelMessageClass(), "exit_desc");
	case Terrain::WALL_DECO:
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(cityLevelMessageClass(), "deco_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(cityLevelMessageClass(), "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals() (:235-240), addCityVisuals() (:242-248), addWallVisuals()
// (:250-255), addCityWallVisuals() (:257-263), GreenFlame (:265-299),
// GreenFlameParticle (:301-308), Smoke (:311-341) and SmokeParticle (:343-368)
// are not ported: VFX need the noosa emitter/particle layer (Emitter,
// PixelParticle, Group, DungeonTilemap, ElmoParticle), and Level has no
// `visuals` Group yet (Level.h lists it as unported).

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
