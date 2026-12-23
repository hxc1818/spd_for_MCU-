// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel (SPN v4.0.3).
// See MiningLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/MiningLevel.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalWisp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalSpinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/MiningLevelPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::noosa::Tilemap;
using spd::game::com::watabou::utils::Random;

namespace {

// Messages.get(MiningLevel.class, key): the class chain Java would walk on a
// miss (MiningLevel -> CavesLevel -> RegularLevel -> Level -> Object).
const messages::MessageClass* miningLevelMessageClass() {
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
	static const messages::MessageClass kMiningLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel",
		&kCavesLevelClass};
	return &kMiningLevelClass;
}

// Java: randomDropCell(MineSmallRoom.class). The class is unported, so the
// base finds no match (see the header).
constexpr const char* kMineSmallRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSmallRoom";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel", MiningLevel);

}  // namespace

const char* MiningLevel::javaClassName() const { return JAVA_CLASS_NAME; }

// Java: @Override public String tilesTex() (:72-83)
const char* MiningLevel::tilesTex() const {
	switch (actors::mobs::npcs::Blacksmith::Quest::Type()) {
	case actors::mobs::npcs::Blacksmith::Quest::CRYSTAL:
		return Assets::Environment::TILES_CAVES_CRYSTAL;
	case actors::mobs::npcs::Blacksmith::Quest::GNOLL:
		return Assets::Environment::TILES_CAVES_GNOLL;
	default:
		return Assets::Environment::TILES_CAVES;
	}
}

// Java: @Override public void playLevelMusic() (:85-88)
void MiningLevel::playLevelMusic() {
	Music::instance().play(Assets::Music::CAVES_TENSE, true);
}

// Java: @Override protected boolean build() (:128-142). PARTIAL.
bool MiningLevel::build() {
	if (CavesLevel::build()) {
		// Java (:131-137): the two darkening overlays.
		spd::Ref<tiles::CustomTilemap> vis =
			spd::makeRef<BorderTopDarken>();
		vis->setRect(0, 0, width(), 1);
		customTiles.add(vis);

		vis = spd::makeRef<BorderWallsDarken>();
		vis->setRect(0, 0, width(), height());
		customWalls.add(vis);

		return true;
	}
	return false;
}

// Java: @Override public int mobLimit() { return super.mobLimit()-1; }
int MiningLevel::mobLimit() const { return CavesLevel::mobLimit() - 1; }

// Java: @Override public float respawnCooldown() { return 3*TIME_TO_RESPAWN; }
// SHADOW -- Level::respawnCooldown is non-virtual in the C++ base.
float MiningLevel::respawnCooldown() { return 3 * TIME_TO_RESPAWN; }

// Java: @Override public Mob createMob() (:158-170).
spd::Ref<actors::mobs::Mob> MiningLevel::createMob() {
	switch (actors::mobs::npcs::Blacksmith::Quest::Type()) {
	case actors::mobs::npcs::Blacksmith::Quest::CRYSTAL:
		return spd::makeRef<actors::mobs::CrystalWisp>();
	case actors::mobs::npcs::Blacksmith::Quest::GNOLL:
		return spd::makeRef<actors::mobs::GnollGuard>();
	case actors::mobs::npcs::Blacksmith::Quest::FUNGI:
		return spd::makeRef<actors::mobs::FungalSpinner>();
	default:
		return spd::makeRef<actors::mobs::Bat>();
	}
}

// Java: @Override public void rollForChampion(Mob m) -- no champions here.
void MiningLevel::rollForChampion(spd::Ref<actors::mobs::Mob> m) { (void)m; }

// Java: @Override protected void createItems() (:183-223). GUARDED.
void MiningLevel::createItems() {
	spd::javaLog(
		"MiningLevel::createItems(): UNPORTED (Bones, Generator, Heap/drop, "
		"Challenges.DARKNESS, Torch)");
}

// Java: @Override public String tileName(int tile) (:231-241)
spd::String MiningLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::MINE_CRYSTAL:
		return messages::Messages::get(miningLevelMessageClass(),
		                               "crystal_name");
	case Terrain::MINE_BOULDER:
		return messages::Messages::get(miningLevelMessageClass(),
		                               "boulder_name");
	default:
		return CavesLevel::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:309-325)
spd::String MiningLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::WALL:
		return messages::Messages::get(miningLevelMessageClass(), "wall_desc");
	case Terrain::WALL_DECO:
		return CavesLevel::tileDesc(tile) + "\n\n" +
		       messages::Messages::get(miningLevelMessageClass(),
		                               "gold_extra_desc");
	case Terrain::MINE_CRYSTAL:
		return messages::Messages::get(miningLevelMessageClass(),
		                               "crystal_desc");
	case Terrain::MINE_BOULDER:
		return messages::Messages::get(miningLevelMessageClass(),
		                               "boulder_desc");
	case Terrain::BARRICADE:
		return messages::Messages::get(miningLevelMessageClass(),
		                               "barricade_desc");
	default:
		return CavesLevel::tileDesc(tile);
	}
}

// Java: @Override public boolean activateTransition(Hero hero,
// LevelTransition transition) (:243-307). PARTIAL.
bool MiningLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	if (transition != nullptr &&
	    transition->type ==
	        features::LevelTransition::Type::BRANCH_ENTRANCE) {
		// Java: if (BRANCH_ENTRANCE && !Blacksmith.Quest.completed()) { ...
		// exit-warning windows ...; return false; }
		// The quest state is unported; the branch is treated as active and the
		// method returns false, which Java does on every path of that branch.
		// UNPORTED: Pickaxe/DarkGold checks, Blacksmith dialog, GameScene.
		spd::javaLog(
			"MiningLevel::activateTransition(): UNPORTED Blacksmith quest "
			"exit dialog; returning false like Java's branch");
		return false;
	}
	return CavesLevel::activateTransition(hero, transition);
}

// Java: @Override public boolean invalidHeroPos(int tile) { return false; }
// SHADOW -- solid tiles are fine for the hero to be in here.
bool MiningLevel::invalidHeroPos(int tile) const {
	(void)tile;
	return false;
}

// Java: @Override protected ArrayList<Room> initRooms() (:90-121). PARTIAL.
MiningLevel::RoomList MiningLevel::initRooms() {
	RoomList initRooms;

	// MineEntrance is unported; the base entrance room stands in so the level
	// still has an entrance.
	roomEntrance = spd::Ref<rooms::Room>(
		rooms::standard::entrance::EntranceRoom::createEntrance());
	initRooms.add(roomEntrance);

	// UNPORTED (:97-118): 1x MineGiantRoom, 3x MineLargeRoom,
	// Random.NormalIntRange(6, 8) x MineSmallRoom, 2x MineSecretRoom. Their
	// constructors and setSizeCat() draws cannot be replayed.
	spd::javaLog(
		"MiningLevel::initRooms(): UNPORTED MineGiantRoom/MineLargeRoom/"
		"MineSmallRoom/MineSecretRoom; only the base entrance room was added");

	return initRooms;
}

// Java: @Override protected Builder builder() (:123-126)
spd::Ref<builders::Builder> MiningLevel::builder() {
	spd::Ref<builders::FigureEightBuilder> b =
		spd::makeRef<builders::FigureEightBuilder>();
	b->setPathLength(0.8f, {1.0f});
	b->setTunnelLength({1.0f}, {1.0f});
	return b;
}

// Java: @Override protected Painter painter() (:144-150)
spd::Ref<painters::Painter> MiningLevel::painter() {
	spd::Ref<painters::MiningLevelPainter> p =
		spd::makeRef<painters::MiningLevelPainter>();
	p->setGold(Random::NormalIntRange(45, 47));
	// Java (:148-149): the FUNGI quest selects water 0.1/6 and grass 0.65/3.
	const bool fungi =
		actors::mobs::npcs::Blacksmith::Quest::Type() ==
		actors::mobs::npcs::Blacksmith::Quest::FUNGI;
	p->setWater(fungi ? 0.1f : 0.35f, 6);
	p->setGrass(fungi ? 0.65f : 0.10f, 3);
	return p;
}

// Java: @Override protected int randomDropCell() (:225-229). SHADOW.
int MiningLevel::randomDropCell() {
	return RegularLevel::randomDropCell(kMineSmallRoom);
}

// ---------------------------------------------------------------------------
// BorderTopDarken (:346-365)
// ---------------------------------------------------------------------------

// Java's instance initializer (:348-350):
//   texture = Assets.Environment.CAVES_QUEST;
MiningLevel::BorderTopDarken::BorderTopDarken() {
	// Java: texture = Assets.Environment.CAVES_QUEST.
	texture = watabou::noosa::Texture::get(Assets::Environment::CAVES_QUEST);
	// tileW/tileH stay at the base defaults (1, 1) until build()'s
	// setRect(0, 0, width, 1).
}

const char* MiningLevel::BorderTopDarken::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$"
	       "BorderTopDarken";
}

// Java: @Override public Tilemap create() (:352-359)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
MiningLevel::BorderTopDarken::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture; the
	// call is kept so the refusal names the real site.
	spd::Ref<Tilemap> v = CustomTilemap::create();
	if (v == nullptr) {
		return nullptr;
	}
	std::vector<int32_t> data(static_cast<size_t>(tileW) *
	                          static_cast<size_t>(tileH));
	// Java: Arrays.fill(data, 1);
	std::fill(data.begin(), data.end(), 1);
	v->map(data, tileW);
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:361-364)
spd::Ref<spd::game::com::watabou::noosa::Image>
MiningLevel::BorderTopDarken::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

// ---------------------------------------------------------------------------
// BorderWallsDarken (:367-394)
// ---------------------------------------------------------------------------

// Java's instance initializer (:369-371):
//   texture = Assets.Environment.CAVES_QUEST;
MiningLevel::BorderWallsDarken::BorderWallsDarken() {
	// TODO(Assets.Environment.CAVES_QUEST): see BorderTopDarken. tileW/tileH
	// are set by build()'s setRect(0, 0, width, height).
}

const char* MiningLevel::BorderWallsDarken::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$"
	       "BorderWallsDarken";
}

// Java: @Override public Tilemap create() (:373-388)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
MiningLevel::BorderWallsDarken::create() {
	spd::Ref<Tilemap> v = CustomTilemap::create();
	if (v == nullptr) {
		return nullptr;
	}
	std::vector<int32_t> data(static_cast<size_t>(tileW) *
	                          static_cast<size_t>(tileH));
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		if (i % tileW == 0 || i % tileW == tileW - 1) {
			data[static_cast<size_t>(i)] = 1;
		} else if (i + 2 * tileW > static_cast<int>(data.size())) {
			data[static_cast<size_t>(i)] = 2;
		} else {
			data[static_cast<size_t>(i)] = -1;
		}
	}
	v->map(data, tileW);
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:390-393)
spd::Ref<spd::game::com::watabou::noosa::Image>
MiningLevel::BorderWallsDarken::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

// The generated registry drops its unportedClass() stubs for these names once
// these registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBorderTopDarken = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$"
	"BorderTopDarken",
	MiningLevel::BorderTopDarken);

const bool kRegisteredBorderWallsDarken = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$"
	"BorderWallsDarken",
	MiningLevel::BorderWallsDarken);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
