// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel (SPN v4.0.3).
// See MiningLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/MiningLevel.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/MiningLevelPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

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

// Java: @Override public String tilesTex() -- GUARDED: Blacksmith.Quest.Type()
// and Assets are unported; the CavesLevel value (nullptr) is the safe one.
const char* MiningLevel::tilesTex() const { return CavesLevel::tilesTex(); }

// Java: @Override public void playLevelMusic() -- GUARDED (Music/Assets).
void MiningLevel::playLevelMusic() {}

// Java: @Override protected boolean build() (:128-142). PARTIAL.
bool MiningLevel::build() {
	if (CavesLevel::build()) {
		// UNPORTED: BorderTopDarken / BorderWallsDarken custom tilemaps
		// (:131-138). They need noosa Tilemap/Image and Level's customTiles/
		// customWalls groups.
		spd::javaLog(
			"MiningLevel::build(): UNPORTED BorderTopDarken/BorderWallsDarken "
			"visuals (noosa Tilemap/Image)");
		return true;
	}
	return false;
}

// Java: @Override public int mobLimit() { return super.mobLimit()-1; }
int MiningLevel::mobLimit() const { return CavesLevel::mobLimit() - 1; }

// Java: @Override public float respawnCooldown() { return 3*TIME_TO_RESPAWN; }
// SHADOW -- Level::respawnCooldown is non-virtual in the C++ base.
float MiningLevel::respawnCooldown() { return 3 * TIME_TO_RESPAWN; }

// Java: @Override public Mob createMob() (:158-170). SHADOW + GUARDED.
spd::Ref<actors::mobs::Mob> MiningLevel::createMob() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"MiningLevel::createMob() is not implemented yet: it needs "
		"Blacksmith.Quest.Type() and the Bat/CrystalWisp/GnollGuard/"
		"FungalSpinner mobs, which are not ported");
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
	// UNPORTED: Blacksmith.Quest.Type() == FUNGI selects water 0.1/6 and
	// grass 0.65/3. The quest is unported, so the default branch is used.
	spd::javaLog(
		"MiningLevel::painter(): UNPORTED Blacksmith.Quest.Type(); using the "
		"default water/grass values");
	p->setWater(0.35f, 6);
	p->setGrass(0.10f, 3);
	return p;
}

// Java: @Override protected int randomDropCell() (:225-229). SHADOW.
int MiningLevel::randomDropCell() {
	return RegularLevel::randomDropCell(kMineSmallRoom);
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
