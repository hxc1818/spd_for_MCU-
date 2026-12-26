// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.SewerBossLevel
// (SPN v4.0.3). See SewerBossLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerBossLevel.h"

#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/SewerPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/GooBossRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using actors::Char;
using painters::Painter;
using rooms::Room;
using rooms::standard::StandardRoom;

namespace {

// LockedFloor's registry key, spelled once. It is the exact javaClassName().
constexpr const char* kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Goo's dotted JVM name. -fno-rtti has no instanceof, so the exact class name
// stands in (Goo has no subclasses).
constexpr const char* kGooName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo";

// Java: unseal()'s anonymous Callback (:205-215) -- end the music once the 5s
// fade-out completes.
class EndMusicCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override { Music::instance().end(); }
};

// Static-archive linkage: seal() reaches LockedFloor through the registry
// (a dotted string) and a template, not through a symbol of its TU. This
// never-invoked thunk keeps the class and its SPD_REGISTER_CLASS initialiser in
// the link; the volatile read in seal() is what matters.
spd::Ref<actors::buffs::LockedFloor> (*volatile const kLinkLockedFloor)() =
	[]() { return spd::makeRef<actors::buffs::LockedFloor>(); };

}  // namespace

// Java: the instance initializer (:56-59)
SewerBossLevel::SewerBossLevel() {
	// SewerLevel's constructor sets the same sewers palette; kept explicit to
	// mirror the Java source.
	color1 = 0x48763c;
	color2 = 0x59994a;
}

const char* SewerBossLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.SewerBossLevel";
}

// Java: @Override public void playLevelMusic() (:60-78)
void SewerBossLevel::playLevelMusic() {
	if (locked) {
		Music::instance().play(Assets::Music::SEWERS_BOSS, true);
		return;
	}

	// Java: for (Mob m : mobs) if (m instanceof Goo) ...
	bool gooAlive = false;
	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		if (m != nullptr && std::strcmp(m->javaClassName(), kGooName) == 0) {
			gooAlive = true;
			break;
		}
	}

	if (gooAlive) {
		Music::instance().end();
	} else {
		Music::instance().playTracks(
			SEWER_TRACK_LIST.data(), SEWER_TRACK_CHANCES.data(),
			static_cast<int>(SEWER_TRACK_LIST.size()), false);
	}
}

// Java: @Override protected ArrayList<Room> initRooms() (:80-100)
SewerBossLevel::RoomList SewerBossLevel::initRooms() {
	RoomList initRooms;

	// Java: initRooms.add( roomEntrance = new SewerBossEntranceRoom() );
	roomEntrance = spd::makeRef<rooms::sewerboss::SewerBossEntranceRoom>();
	initRooms.add(roomEntrance);
	// Java: initRooms.add( roomExit = new SewerBossExitRoom() );
	roomExit = spd::makeRef<rooms::sewerboss::SewerBossExitRoom>();
	initRooms.add(roomExit);

	const int standards = standardRooms(true);
	for (int i = 0; i < standards; i++) {
		// Same policy as RegularLevel/SewerLevel: createRoom() aborts loudly
		// with the Java name when the depth table selects an unported room.
		StandardRoom* const s = StandardRoom::createRoom();
		// force to normal size
		s->setSizeCat(0, 0);
		initRooms.add(RoomRef(s));
	}

	const spd::Ref<rooms::sewerboss::GooBossRoom> gooRoom =
		rooms::sewerboss::GooBossRoom::randomGooRoom();
	initRooms.add(gooRoom);
	// Java casts the builder to FigureEightBuilder; builder() is this class's
	// own override, so the static cast is safe by construction. A direct
	// initRooms() call without build() would be Java's NPE.
	if (builder_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SewerBossLevel::initRooms(): builder is null (Java NPE'd on the "
			"FigureEightBuilder cast)");
	}
	static_cast<builders::FigureEightBuilder&>(*builder_).setLandmarkRoom(
		gooRoom);
	// Java: initRooms.add(new RatKingRoom()); -- unported secret room, and its
	// constructor draws no RNG, so skipping it keeps the sequence identical.
	return initRooms;
}

// Java: @Override protected int standardRooms(boolean forceMax) (:102-107)
int SewerBossLevel::standardRooms(bool forceMax) {
	if (forceMax) return 3;
	// 2 to 3, average 2.5
	return 2 + Random::chances(std::vector<float>{1.0f, 1.0f});
}

// Java: protected Builder builder() (:109-116)
spd::Ref<builders::Builder> SewerBossLevel::builder() {
	// Java evaluates the Random.Float argument before setLoopShape; C++
	// argument evaluation order is unspecified, so hoist the draw.
	const float intensity = Random::Float(0.3f, 0.8f);
	spd::Ref<builders::FigureEightBuilder> b =
		spd::makeRef<builders::FigureEightBuilder>();
	b->setLoopShape(2, intensity, 0.0f);
	b->setPathLength(1.0f, std::vector<float>{1.0f});
	b->setTunnelLength(std::vector<float>{1.0f, 2.0f},
	                   std::vector<float>{1.0f});
	return b;
}

// Java: @Override protected Painter painter() (:118-124)
spd::Ref<painters::Painter> SewerBossLevel::painter() {
	spd::Ref<painters::SewerPainter> p = spd::makeRef<painters::SewerPainter>();
	p->setWater(0.50f, 5);
	p->setGrass(0.20f, 4);
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: protected int nTraps() (:126-128)
int SewerBossLevel::nTraps() {
	return 0;
}

// Java: @Override protected void createMobs() (:130-132) -- empty: the Goo
// boss is spawned by the arena room, not by the mob tables.
void SewerBossLevel::createMobs() {}

// Java: public Actor addRespawner() (:146-149)
spd::Ref<actors::Actor> SewerBossLevel::addRespawner() {
	// Boss levels have no respawner.
	return spd::Ref<actors::Actor>();
}

// Java: @Override public int randomRespawnCell(Char ch) (:151-161)
int SewerBossLevel::randomRespawnCell(Char* ch) {
	if (roomEntrance == nullptr) {
		// Java iterates roomEntrance and NPEs on null.
		spd::throwJavaException(
			"NullPointerException",
			"SewerBossLevel::randomRespawnCell(): roomEntrance is null");
	}

	std::vector<int> candidates;
	for (const Point& p : roomEntrance->getPoints()) {
		const int cell = pointToCell(p);
		if (cell < 0 || static_cast<size_t>(cell) >= passable.size()) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "SewerBossLevel::randomRespawnCell: cell "
			                        "%d, passable %d",
			                        cell, static_cast<int>(passable.size()));
		}
		if (passable[static_cast<size_t>(cell)] &&
		    roomEntrance->inside(p) &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!Char::hasProp(ch, Char::Property::LARGE) ||
		     openSpace[static_cast<size_t>(cell)])) {
			candidates.push_back(cell);
		}
	}

	if (candidates.empty()) {
		return -1;
	}
	return *Random::element(candidates);
}

// Java: @Override protected void createItems() (:134-144)
void SewerBossLevel::createItems() {
	// Java (:141-154):
	//   Random.pushGenerator(Random.Long());
	//   ArrayList<Item> bonesItems = Bones.get();
	//   if (bonesItems != null) { ...drop remains... }
	//   Random.popGenerator();
	// The Long is drawn from the CURRENT generator before the push, so the
	// outer sequence advances by exactly one Long.
	Random::pushGenerator(Random::Long());
	{
		const std::optional<spd::ArrayList<spd::Ref<items::Item>>> bonesItems =
			Bones::get();
		if (bonesItems.has_value()) {
			// Java: pos = pointToCell(roomEntrance.random()) -- NPEs when the
			// entrance room is null.
			if (roomEntrance == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SewerBossLevel::createItems(): roomEntrance is null");
			}
			int pos;
			do {
				pos = pointToCell(roomEntrance->random());
			} while (pos == entrance() ||
			         solid[static_cast<size_t>(pos)] != 0);
			for (const spd::Ref<items::Item>& i : bonesItems->vec()) {
				drop(i, pos)->setHauntedIfCursed().type =
					items::Heap::Type::REMAINS;
			}
		}
	}
	Random::popGenerator();
}

// Java: @Override public void seal() (:163-181)
void SewerBossLevel::seal() {
	if (locked) return;

	// Java: super.seal() -- Level.seal():
	//   if (!locked) { locked = true;
	//                  Buff.affect(Dungeon.hero, LockedFloor.class); }
	// Same body as Level::seal(); kept inline so the LockedFloor linker
	// anchor (kLinkLockedFloor) stays in this TU. A null hero is Java's NPE,
	// kept by Buff::affect.
	locked = true;
	(void)kLinkLockedFloor;
	actors::buffs::Buff::affect<actors::buffs::LockedFloor>(Dungeon::hero,
	                                                        kLockedFloor);

	Statistics::qualifiedForBossChallengeBadge = true;

	Level::set(entrance(), Terrain::WATER);
	scenes::GameScene::updateMap(entrance());
	scenes::GameScene::ripple(entrance());
	// Java's Music.INSTANCE.play(SEWERS_BOSS, true) render-thread callback runs
	// inline here (there is no render thread in the port).
	Music::instance().play(Assets::Music::SEWERS_BOSS, true);
}

// Java: @Override public void unseal() (:183-202)
void SewerBossLevel::unseal() {
	if (!locked) return;

	// Java: super.unseal() -- Level.unseal():
	//   if (locked) { locked = false;
	//     if (Dungeon.hero.buff(LockedFloor.class) != null)
	//       Dungeon.hero.buff(LockedFloor.class).detach(); }
	// Same body as Level::unseal() (see seal()); Buff::detach refuses a null
	// hero loudly, like Java's NPE.
	locked = false;
	actors::buffs::Buff::detach(Dungeon::hero, kLockedFloor);

	Level::set(entrance(), Terrain::ENTRANCE);
	scenes::GameScene::updateMap(entrance());
	// Java's render-thread Music fadeOut(5f, -> end()) callback is armed inline instead.
	Music::instance().fadeOut(5.0f, spd::makeRef<EndMusicCallback>());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:216-220)
void SewerBossLevel::restoreFromBundle(spd::Bundle& bundle) {
	RegularLevel::restoreFromBundle(bundle);
	// The boss floor reuses the entrance room as its exit room object.
	roomExit = roomEntrance;
}

// addVisuals() (:204-214) is not ported: PrisonLevel.Torch is a VFX and Level
// has no visuals Group (SewerLevel documents the same guard).

// Registry identity. The name is a LITERAL on purpose: the generator only
// recognises string-literal registrations (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.SewerBossLevel",
	SewerBossLevel);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
