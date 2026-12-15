// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel (SPN v4.0.3).
// See PrisonLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/PrisonPainter.h"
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

}  // namespace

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
	// unported: Music, Assets (PRISON_TRACK_LIST/PRISON_TRACK_CHANCES,
	// PRISON_TENSE), Wandmaker.Quest.active() and Statistics.amuletObtained.
	// Java's tables (:68-71) are
	//   PRISON_TRACK_LIST = { PRISON_1, PRISON_2, PRISON_2, PRISON_1,
	//                         PRISON_3, PRISON_3 }
	//   PRISON_TRACK_CHANCES = { 1, 1, 0.5, 0.25, 1, 0.5 }
	// There is no audio layer in the port; Level::playLevelMusic() is a no-op
	// too. Java also caches wandmakerQuestWasActive here (:80); the quest flag
	// is unobservable, so the field stays null (see the header).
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
	// unported: every Trap subclass. Java:
	//   { ChillingTrap, ShockingTrap, ToxicTrap, BurningTrap, PoisonDartTrap,
	//     AlarmTrap, OozeTrap, GrippingTrap,
	//     ConfusionTrap, FlockTrap, SummoningTrap, TeleportationTrap,
	//     GatewayTrap, GeyserTrap }
	// Returning empty keeps setTraps(..., {}, {}) safe: no trap is placed.
	return {};
}

// Java: @Override protected float[] trapChances() (:134-140)
std::vector<float> PrisonLevel::trapChances() {
	// unported: matched to the empty trapClasses(). Java:
	//   { 4, 4, 4, 4, 4, 2, 2, 2, 1, 1, 1, 1, 1, 1 }
	return {};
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
	// level music. Wandmaker.Quest, Game.runOnRenderThread and Music are not
	// ported (there is no audio layer), and the quest flag cannot even be
	// observed here, so this is a documented no-op: the cached value stays
	// Java's null (std::nullopt) instead of guessing "inactive".
	(void)wandmakerQuestWasActive;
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
