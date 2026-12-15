// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultFinalRoom
// (SPN v4.0.3). See VaultFinalRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;
using standard::EmptyRoom;

namespace {

// Java's Bundle keys (:383-388), verbatim.
constexpr const char kEntryDoorX[] = "entry_door_x";
constexpr const char kEntryDoorY[] = "entry_door_y";
constexpr const char kLockedDoorX[] = "locked_door_x";
constexpr const char kLockedDoorY[] = "locked_door_y";
constexpr const char kWarnState[] = "warn_state";
constexpr const char kLockTriggered[] = "lock_triggered";

// Java's Ring hierarchy test, spelled as the registry name.
constexpr const char kRingName[] =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";

}  // namespace

int VaultFinalRoom::minWidth() const { return 21; }
int VaultFinalRoom::maxWidth() const { return 21; }
int VaultFinalRoom::minHeight() const { return 21; }
int VaultFinalRoom::maxHeight() const { return 21; }

bool VaultFinalRoom::isExit() const { return true; }

bool VaultFinalRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

bool VaultFinalRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

bool VaultFinalRoom::canPlaceItem(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

void VaultFinalRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fillEllipse(level, *this, 5, Terrain::EMPTY_SP);

	const Point c = center();

	// UNPORTED: MarkerTiles marker = new MarkerTiles();
	//   marker.pos(c.x-4, c.y-4); level.customTiles.add(marker);
	// MarkerTiles is a visual CustomTilemap needing Assets.Environment.
	// CITY_QUEST and a noosa Tilemap.

	// Java names this local `entrance`, which in C++ would hide the entrance()
	// method inside its own initialiser; see the header.
	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	EmptyRoom entry;
	EmptyRoom treasure;
	if (entranceDoor->x == left) {
		entry.set(left + 1, top + 5, left + 3, bottom - 5);
		entryDoor.emplace(left + 4, c.y);
		treasure.set(right - 3, top + 3, right - 1, bottom - 3);
		lockedDoor.emplace(right - 4, c.y);
	} else if (entranceDoor->x == right) {
		treasure.set(left + 1, top + 3, left + 3, bottom - 3);
		lockedDoor.emplace(left + 4, c.y);
		entry.set(right - 3, top + 5, right - 1, bottom - 5);
		entryDoor.emplace(right - 4, c.y);
	} else if (entranceDoor->y == top) {
		entry.set(left + 5, top + 1, right - 5, top + 3);
		entryDoor.emplace(c.x, top + 4);
		treasure.set(left + 3, bottom - 3, right - 3, bottom - 1);
		lockedDoor.emplace(c.x, bottom - 4);
	} else {
		treasure.set(left + 3, top + 1, right - 3, top + 3);
		lockedDoor.emplace(c.x, top + 4);
		entry.set(left + 5, bottom - 3, right - 5, bottom - 1);
		entryDoor.emplace(c.x, bottom - 4);
	}

	Painter::set(level, *entryDoor, Terrain::DOOR);
	Painter::set(level, *lockedDoor, Terrain::LOCKED_DOOR);
	Painter::fill(level, entry, Terrain::CUSTOM_DECO_EMPTY);

	// UNPORTED: Carpet carpet = new Carpet();
	//   carpet.setRect(entry.left, entry.top, entry.width(), entry.height());
	//   level.customTiles.add(carpet);
	// Carpet needs Assets.Environment.CITY_QUEST and the noosa Tilemap.

	spd::ArrayList<int> treasureSpots;

	if (entry.width() > entry.height()) {
		Painter::set(level, entry.left + 1, entry.top + 1, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 3, entry.top + 1, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 7, entry.top + 1, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 9, entry.top + 1, Terrain::REGION_DECO);
		// UNPORTED: carpet.overrideTile(level, entry.left+1, entry.top+1,
		//   Carpet.CITY_PEDESTAL); and the same for +3, +7, +9.

		treasureSpots.add(treasure.left + 1 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 3 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 5 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 7 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 9 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 11 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 13 + (treasure.top + 1) * level.width());
	} else {
		Painter::set(level, entry.left + 1, entry.top + 1, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 1, entry.top + 3, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 1, entry.top + 7, Terrain::REGION_DECO);
		Painter::set(level, entry.left + 1, entry.top + 9, Terrain::REGION_DECO);
		// UNPORTED: carpet.overrideTile(level, entry.left+1, entry.top+1,
		//   Carpet.CITY_PEDESTAL); and the same for +3, +7, +9.

		treasureSpots.add(treasure.left + 1 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 3) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 5) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 7) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 9) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 11) * level.width());
		treasureSpots.add(treasure.left + 1 + (treasure.top + 13) * level.width());
	}

	Painter::fill(level, treasure, Terrain::EMPTY_SP);

	for (const int cell : treasureSpots.vec()) {
		Painter::set(level, cell, Terrain::PEDESTAL);
	}

	// Java: level.drop(new ImpStatue(), treasureSpots.remove(3));
	// Level::drop is a loud stub (Item/Heap placement). The list removal is
	// kept so the remaining list state matches Java's.
	treasureSpots.remove(3);
	spd::javaLog(
		"VaultFinalRoom::paint(): UNPORTED ImpStatue drop (Level::drop is a "
		"loud stub)");

	Random::shuffle(treasureSpots.vec());

	// UNPORTED: for (Item i : Imp.Quest.rewardOptions)
	//               level.drop(i, treasureSpots.remove(0));
	//           Imp.Quest.rewardOptions.clear();
	// The Imp NPC and its Quest state are not ported.

	// UNPORTED: the custom visuals (:241-259).
	//   VaultTreasure vis = new VaultTreasure();
	//   vis.setRect(treasure.left, treasure.top-1, treasure.width(),
	//               treasure.height()+1); level.customTiles.add(vis);
	//   FinalRoomDoor doorVis = new FinalRoomDoor(); ... (twice)
	//   FinalRoomDoorOverhang doorOver = ...; level.customWalls.add(...)
	// All are noosa/Assets visuals; see VaultFinalRoom.h.
}

void VaultFinalRoom::processHeroStep(actors::hero::Hero& hero) {
	if (lockTriggered) {
		return;
	}

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::processHeroStep(): Dungeon.level is null");
	}
	if (!lockedDoor.has_value()) {
		// Java dereferences lockedDoor.x/y -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::processHeroStep(): lockedDoor is null");
	}

	const Point heroPos = Dungeon::level->cellToPoint(hero.pos);
	const int distance =
		spd::Math::max(spd::Math::abs(heroPos.x - lockedDoor->x),
		               spd::Math::abs(heroPos.y - lockedDoor->y));

	if (distance <= 3) {
		int bossPoss = Dungeon::level->pointToCell(center());
		// If something occupies the space, try to move the boss to an
		// adjacent cell.
		if (actors::Actor::findChar(bossPoss) != nullptr) {
			spd::ArrayList<int> candidates;
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				if (actors::Actor::findChar(bossPoss + i) == nullptr) {
					candidates.add(bossPoss + i);
				}
			}
			if (!candidates.isEmpty()) {
				bossPoss = *Random::element(candidates.vec());
				// If there are no adjacent cells, wait and do nothing.
			} else {
				return;
			}
		}
		(void)bossPoss;
		// UNPORTED: the door lock + boss spawn (:290-305).
		//   Level.set(pointToCell(entryDoor), Terrain.LOCKED_DOOR);
		//   GameScene.updateMap(...);
		//   VaultBossElemental boss = new VaultBossElemental();
		//   boss.pos = bossPoss; GameScene.add(boss, 1);
		//   boss.fieldOfView = new boolean[Dungeon.level.length()];
		//   Dungeon.level.updateFieldOfView(boss, boss.fieldOfView);
		//   boss.aggro(Dungeon.hero); boss.sprite.turnTo(...);
		//   boss.setElementalForm(boss.curForm()); Dungeon.level.seal();
		//   Level.set(...); GameScene.updateMap(...);
		//   lockTriggered = true;
		// VaultBossElemental is a Wave 33A registry stub, GameScene.updateMap
		// does not exist in the headless port, and the hero/sprite visuals
		// are unported.
		spd::javaLog(
			"VaultFinalRoom::processHeroStep(): UNPORTED boss spawn/door "
			"lock (VaultBossElemental + GameScene)");
	} else if (distance == 4 && warnState < 2) {
		// UNPORTED: GLog.n(Messages.get(VaultFinalRoom.class,
		//   "final_warning")); Sample.INSTANCE.play(Assets.Sounds.CHARGEUP);
		// GLog, Sample and Assets are unported. The visible state change is
		// the hero interrupt below.
		hero.interrupt();
		warnState = 2;
	} else if (distance >= 5 && warnState == 2) {
		warnState = 1;
	} else if (distance <= 10 && warnState < 1) {
		hero.interrupt();
		// UNPORTED: ShatteredPixelDungeon.runOnRenderThread(new Callback() {
		//   ... the prepared/unprepared WndTitledMessage warning ... });
		// This needs the render thread, ImpSprite, WndTitledMessage and the
		// hero's belongings inspection.
		warnState = 1;
	} else if (distance > 12) {
		warnState = 0;
	}
}

bool VaultFinalRoom::elementalWasSummoned() const { return lockTriggered; }

void VaultFinalRoom::unlock() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::unlock(): Dungeon.level is null");
	}
	if (!entryDoor.has_value() || !lockedDoor.has_value()) {
		// Java dereferences entryDoor/lockedDoor -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::unlock(): entryDoor/lockedDoor is null");
	}

	Level::set(Dungeon::level->pointToCell(*entryDoor), Terrain::DOOR);
	// GameScene.updateMap(...) -- UNPORTED (no such method in the headless
	// GameScene).
	Level::set(Dungeon::level->pointToCell(*lockedDoor), Terrain::DOOR);
	// GameScene.updateMap(...) -- UNPORTED.

	for (const auto& h : Dungeon::level->heaps.valueList().vec()) {
		if (h == nullptr) {
			// Java: h.peek() on a null heap -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"VaultFinalRoom::unlock(): null heap");
		}
		const spd::Ref<items::Item> i = h->peek();
		// Only final treasure rings don't have level known.
		if (i != nullptr && i->isInstanceOf(kRingName) && !i->levelKnown) {
			i->identify(false);
		}
	}
}

void VaultFinalRoom::storeInBundle(spd::Bundle& bundle) const {
	SpecialRoom::storeInBundle(bundle);

	if (!entryDoor.has_value() || !lockedDoor.has_value()) {
		// Java dereferences the fields -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"VaultFinalRoom::storeInBundle(): entryDoor/lockedDoor is null");
	}
	bundle.putInt(kEntryDoorX, entryDoor->x);
	bundle.putInt(kEntryDoorY, entryDoor->y);

	bundle.putInt(kLockedDoorX, lockedDoor->x);
	bundle.putInt(kLockedDoorY, lockedDoor->y);

	bundle.putInt(kWarnState, warnState);
	bundle.putBool(kLockTriggered, lockTriggered);
}

void VaultFinalRoom::restoreFromBundle(spd::Bundle& bundle) {
	SpecialRoom::restoreFromBundle(bundle);

	entryDoor.emplace(bundle.getInt(kEntryDoorX), bundle.getInt(kEntryDoorY));
	lockedDoor.emplace(bundle.getInt(kLockedDoorX),
	                   bundle.getInt(kLockedDoorY));

	warnState = bundle.getInt(kWarnState);
	lockTriggered = bundle.getBoolean(kLockTriggered);
}

const char* VaultFinalRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultFinalRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom",
	VaultFinalRoom);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
