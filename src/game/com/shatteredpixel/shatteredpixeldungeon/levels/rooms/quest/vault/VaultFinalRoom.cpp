// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultFinalRoom
// (SPN v4.0.3). See VaultFinalRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"

#include <cstdint>
#include <vector>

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Tilemap.h"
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

// The nested CustomTilemaps' binary names (registry keys and Messages chains).
const char* const kMarkerTilesName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$MarkerTiles";
const char* const kFinalRoomDoorName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$FinalRoomDoor";
const char* const kFinalRoomDoorOverhangName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$FinalRoomDoorOverhang";
const char* const kVaultTreasureName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$VaultTreasure";

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes level.map unchecked and throws
// ArrayIndexOutOfBoundsException; std::vector would be undefined behaviour.
int32_t mapAt(const Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

int32_t javaGet(const std::vector<int>& a, int i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int>& a, int i, int value, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Java: DungeonTileSheet.tileVariance[cell] (a signed byte), checked.
int8_t varianceAt(int cell, const char* where) {
	const std::vector<int8_t>& variance = tiles::DungeonTileSheet::tileVariance;
	if (cell < 0 || static_cast<size_t>(cell) >= variance.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: tileVariance[%d], length %d", where,
		                        cell, static_cast<int>(variance.size()));
	}
	return variance[static_cast<size_t>(cell)];
}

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

	// Java: MarkerTiles marker = new MarkerTiles();
	//       marker.pos(c.x-4, c.y-4); level.customTiles.add(marker);
	spd::Ref<MarkerTiles> marker = spd::makeRef<MarkerTiles>();
	marker->pos(c.x - 4, c.y - 4);
	level.customTiles.add(marker);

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

	// Java: Carpet carpet = new Carpet();
	//       carpet.setRect(entry.left, entry.top, entry.width(),
	//                      entry.height());
	//       level.customTiles.add(carpet);
	spd::Ref<tiles::custom::Carpet> carpet =
		spd::makeRef<tiles::custom::Carpet>();
	carpet->setRect(entry.left, entry.top, entry.width(), entry.height());
	level.customTiles.add(carpet);

	spd::ArrayList<int> treasureSpots;

	if (entry.width() > entry.height()) {
		Painter::set(level, entry.left + 1, entry.top + 1, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 1, entry.top + 1,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 3, entry.top + 1, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 3, entry.top + 1,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 7, entry.top + 1, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 7, entry.top + 1,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 9, entry.top + 1, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 9, entry.top + 1,
		                     tiles::custom::Carpet::CITY_PEDESTAL);

		treasureSpots.add(treasure.left + 1 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 3 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 5 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 7 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 9 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 11 + (treasure.top + 1) * level.width());
		treasureSpots.add(treasure.left + 13 + (treasure.top + 1) * level.width());
	} else {
		Painter::set(level, entry.left + 1, entry.top + 1, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 1, entry.top + 1,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 1, entry.top + 3, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 1, entry.top + 3,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 1, entry.top + 7, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 1, entry.top + 7,
		                     tiles::custom::Carpet::CITY_PEDESTAL);
		Painter::set(level, entry.left + 1, entry.top + 9, Terrain::REGION_DECO);
		carpet->overrideTile(level, entry.left + 1, entry.top + 9,
		                     tiles::custom::Carpet::CITY_PEDESTAL);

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
	// Level::drop is a loud stub, so the rewardOptions drops cannot run (and
	// the list must not be cleared without them).

	// Java (:241-259): the treasure and door visuals.
	//   VaultTreasure vis = new VaultTreasure();
	//   vis.setRect(treasure.left, treasure.top-1, treasure.width(),
	//               treasure.height()+1); level.customTiles.add(vis);
	spd::Ref<VaultTreasure> vis = spd::makeRef<VaultTreasure>();
	vis->setRect(treasure.left, treasure.top - 1, treasure.width(),
	             treasure.height() + 1);
	level.customTiles.add(vis);

	//   FinalRoomDoor doorVis = new FinalRoomDoor();
	//   doorVis.pos(entryDoor.x, entryDoor.y); level.customTiles.add(doorVis);
	spd::Ref<FinalRoomDoor> doorVis = spd::makeRef<FinalRoomDoor>();
	doorVis->pos(entryDoor->x, entryDoor->y);
	level.customTiles.add(doorVis);

	//   doorVis = new FinalRoomDoor();
	//   doorVis.pos(lockedDoor.x, lockedDoor.y); level.customTiles.add(doorVis);
	doorVis = spd::makeRef<FinalRoomDoor>();
	doorVis->pos(lockedDoor->x, lockedDoor->y);
	level.customTiles.add(doorVis);

	//   FinalRoomDoorOverhang doorOver = new FinalRoomDoorOverhang();
	//   doorOver.pos(entryDoor.x, entryDoor.y-1); level.customWalls.add(...);
	spd::Ref<FinalRoomDoorOverhang> doorOver =
		spd::makeRef<FinalRoomDoorOverhang>();
	doorOver->pos(entryDoor->x, entryDoor->y - 1);
	level.customWalls.add(doorOver);

	//   doorOver = new FinalRoomDoorOverhang();
	//   doorOver.pos(lockedDoor.x, lockedDoor.y-1); level.customWalls.add(...);
	doorOver = spd::makeRef<FinalRoomDoorOverhang>();
	doorOver->pos(lockedDoor->x, lockedDoor->y - 1);
	level.customWalls.add(doorOver);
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
		// GameScene.updateMap does not exist in the headless port and the
		// hero/sprite visuals are unported.
		spd::javaLog(
			"VaultFinalRoom::processHeroStep(): UNPORTED boss spawn/door "
			"lock (GameScene)");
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

// ---------------------------------------------------------------------------
// MarkerTiles (:420-472)
// ---------------------------------------------------------------------------

// Java's instance initializer (:422-425):
//   texture = Assets.Environment.CITY_QUEST; tileW = tileH = 9;
VaultFinalRoom::MarkerTiles::MarkerTiles() {
	// TODO(Assets): Assets.Environment.CITY_QUEST is not ported, so `texture`
	// stays null; CustomTilemap::create() then refuses loudly.
	tileW = 9;
	tileH = 9;
}

// Java: @Override public Tilemap create() (:429-434)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
VaultFinalRoom::MarkerTiles::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	// Java: v.map(mapSimpleImage(5, 4, TEX_WIDTH), 9);
	if (v != nullptr) {
		v->map(mapSimpleImage(5, 4, TEX_WIDTH), 9);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:436-447)
spd::Ref<spd::game::com::watabou::noosa::Image>
VaultFinalRoom::MarkerTiles::image(int x, int y) {
	// no examine image on sides
	if (x == 0 || y == 0 || x == tileW - 1 || y == tileH - 1) {
		return nullptr;
	}
	// ...or corners 1 in from the sides
	if ((x == 1 || x == tileW - 2) && (y == 1 || y == tileH - 2)) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

// Java: @Override public String name(int tileX, int tileY) (:449-452)
const char* VaultFinalRoom::MarkerTiles::name(int x, int y) {
	(void)x;
	(void)y;
	static const messages::MessageClass kChain{kMarkerTilesName, nullptr};
	static const spd::String kText =
		messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

// Java: @Override public String desc(int tileX, int tileY) (:454-457)
const char* VaultFinalRoom::MarkerTiles::desc(int x, int y) {
	(void)x;
	(void)y;
	static const messages::MessageClass kChain{kMarkerTilesName, nullptr};
	static const spd::String kText =
		messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:459-470)
void VaultFinalRoom::MarkerTiles::restoreFromBundle(spd::Bundle& bundle) {
	CustomTilemap::restoreFromBundle(bundle);

	// prior to BETA-4
	if (tileW == 7) {
		tileW = 9;
		tileH = 9;
		tileX -= 1;
		tileY -= 1;
	}
}

const char* VaultFinalRoom::MarkerTiles::javaClassName() const {
	return kMarkerTilesName;
}

// ---------------------------------------------------------------------------
// FinalRoomDoor (:473-555)
// ---------------------------------------------------------------------------

// Java's instance initializer (:475-478):
//   texture = Assets.Environment.CITY_QUEST; tileW = tileH = 1;
VaultFinalRoom::FinalRoomDoor::FinalRoomDoor() {
	// TODO(Assets): CITY_QUEST is not ported; see MarkerTiles().
	tileW = 1;
	tileH = 1;
}

// Java: @Override public Tilemap create() (:480-487)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
VaultFinalRoom::FinalRoomDoor::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	// Java: int[] data = new int[1]; updateCell(0, data); v.map(data, tileW);
	std::vector<int> data(1);
	updateCell(0, data);
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override protected boolean updateCell(int cell, int[] data)
// (:489-493)
bool VaultFinalRoom::FinalRoomDoor::updateCell(int cell,
                                               std::vector<int>& data) {
	(void)cell;
	updateAll(data);
	return true;
}

// Java: @Override protected void updateAll(int[] data) (:495-525)
void VaultFinalRoom::FinalRoomDoor::updateAll(std::vector<int>& data) {
	Level& level = levelOrThrow("FinalRoomDoor::updateAll");
	const int w = level.width();
	const int cell = tileX + tileY * w;

	// Horizontal
	if (mapAt(level, cell + w, "FinalRoomDoor::updateAll") != Terrain::WALL) {
		const int32_t here = mapAt(level, cell, "FinalRoomDoor::updateAll");
		if (here == Terrain::OPEN_DOOR || here == Terrain::EMBERS) {
			javaSet(data, 0, 16 * 9 + 1, "FinalRoomDoor::updateAll");
		} else if (here == Terrain::DOOR) {
			javaSet(data, 0, 16 * 9 + 2, "FinalRoomDoor::updateAll");
		} else if (here == Terrain::LOCKED_DOOR) {
			javaSet(data, 0, 16 * 9 + (level.locked ? 3 : 2),
			        "FinalRoomDoor::updateAll");
		}
		if (mapAt(level, cell + w, "FinalRoomDoor::updateAll") !=
		    Terrain::EMPTY_SP) {
			javaSet(data, 0, javaGet(data, 0, "FinalRoomDoor::updateAll") + 16,
			        "FinalRoomDoor::updateAll");
		} else if (mapAt(level, cell - w, "FinalRoomDoor::updateAll") !=
		           Terrain::EMPTY_SP) {
			javaSet(data, 0, javaGet(data, 0, "FinalRoomDoor::updateAll") + 32,
			        "FinalRoomDoor::updateAll");
		}

		// Vertical
	} else {
		javaSet(data, 0, 16 * 12, "FinalRoomDoor::updateAll");

		if (mapAt(level, cell - 1, "FinalRoomDoor::updateAll") !=
		    Terrain::EMPTY_SP) {
			javaSet(data, 0, javaGet(data, 0, "FinalRoomDoor::updateAll") + 1,
			        "FinalRoomDoor::updateAll");
		} else if (mapAt(level, cell + 1, "FinalRoomDoor::updateAll") !=
		           Terrain::EMPTY_SP) {
			javaSet(data, 0, javaGet(data, 0, "FinalRoomDoor::updateAll") + 2,
			        "FinalRoomDoor::updateAll");
		}
	}
}

// Java: @Override public Image image(int tileX, int tileY) (:527-540)
spd::Ref<spd::game::com::watabou::noosa::Image>
VaultFinalRoom::FinalRoomDoor::image(int x, int y) {
	(void)x;
	(void)y;
	Level& level = levelOrThrow("FinalRoomDoor::image");
	if (mapAt(level, this->tileX + this->tileY * level.width(),
	          "FinalRoomDoor::image") == Terrain::EMBERS) {
		return nullptr;
	}
	// always shows the door as facing the hero
	// Java: Image img = new Image(texture);
	spd::Ref<spd::game::com::watabou::noosa::Image> img =
		spd::makeRef<spd::game::com::watabou::noosa::Image>(texture);
	if (!level.locked) {
		img->frame(32, 140, 16, 16);
	} else {
		img->frame(48, 140, 16, 16);
	}
	return img;
}

// Java: @Override public String desc(int tileX, int tileY) (:542-553)
const char* VaultFinalRoom::FinalRoomDoor::desc(int x, int y) {
	// Java: if (Messages.lang() == Languages.ENGLISH) -- Languages is not
	// ported; the port's language seam exposes the same choice as the code.
	if (messages::Messages::languageCode() == "en") {
		Level& level = levelOrThrow("FinalRoomDoor::desc");
		if (!level.locked) {
			static const messages::MessageClass kChain{kFinalRoomDoorName,
			                                           nullptr};
			static const spd::String kText =
				messages::Messages::get(&kChain, "desc");
			return kText.c_str();
		} else {
			static const messages::MessageClass kChain{kFinalRoomDoorName,
			                                           nullptr};
			static const spd::String kText =
				messages::Messages::get(&kChain, "desc_locked");
			return kText.c_str();
		}
	} else {
		return CustomTilemap::desc(x, y);
	}
}

const char* VaultFinalRoom::FinalRoomDoor::javaClassName() const {
	return kFinalRoomDoorName;
}

// ---------------------------------------------------------------------------
// FinalRoomDoorOverhang (:556-618)
// ---------------------------------------------------------------------------

// Java's instance initializer (:558-562):
//   texture = Assets.Environment.CITY_QUEST; tileW = 1; tileH = 2;
VaultFinalRoom::FinalRoomDoorOverhang::FinalRoomDoorOverhang() {
	// TODO(Assets): CITY_QUEST is not ported; see MarkerTiles().
	tileW = 1;
	tileH = 2;  // always placed 1 tile above door, for vertical overlap
}

// Java: @Override public Tilemap create() (:564-571)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
VaultFinalRoom::FinalRoomDoorOverhang::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	// Java: int[] data = new int[2]; updateCell(0, data); v.map(data, tileW);
	std::vector<int> data(2);
	updateCell(0, data);
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override protected boolean updateCell(int cell, int[] data)
// (:573-577)
bool VaultFinalRoom::FinalRoomDoorOverhang::updateCell(
	int cell, std::vector<int>& data) {
	(void)cell;
	updateAll(data);
	return true;
}

// Java: @Override protected void updateAll(int[] data) (:579-615)
void VaultFinalRoom::FinalRoomDoorOverhang::updateAll(
	std::vector<int>& data) {
	Level& level = levelOrThrow("FinalRoomDoorOverhang::updateAll");
	const int w = level.width();
	const int cell = tileX + tileY * w + w;  // cell of the door

	// Horizontal
	if (mapAt(level, cell + w, "FinalRoomDoorOverhang::updateAll") !=
	    Terrain::WALL) {
		javaSet(data, 1, -1, "FinalRoomDoorOverhang::updateAll");  // no second row for horizontal
		const int32_t here =
			mapAt(level, cell, "FinalRoomDoorOverhang::updateAll");
		if (here == Terrain::OPEN_DOOR || here == Terrain::EMBERS) {
			javaSet(data, 0, -1, "FinalRoomDoorOverhang::updateAll");
		} else if (here == Terrain::DOOR) {
			javaSet(data, 0, 16 * 8 + 2, "FinalRoomDoorOverhang::updateAll");
		} else if (here == Terrain::LOCKED_DOOR) {
			javaSet(data, 0, 16 * 8 + (level.locked ? 3 : 2),
			        "FinalRoomDoorOverhang::updateAll");
		}

		// vertical
	} else {
		const int32_t here =
			mapAt(level, cell, "FinalRoomDoorOverhang::updateAll");
		if (here == Terrain::OPEN_DOOR || here == Terrain::EMBERS) {
			javaSet(data, 0, -1, "FinalRoomDoorOverhang::updateAll");
			javaSet(data, 1, -1, "FinalRoomDoorOverhang::updateAll");
		} else if (here == Terrain::DOOR) {
			javaSet(data, 0, 16 * 13, "FinalRoomDoorOverhang::updateAll");
			javaSet(data, 1, 16 * 13 + 3,
			        "FinalRoomDoorOverhang::updateAll");
		} else if (here == Terrain::LOCKED_DOOR) {
			javaSet(data, 0, 16 * 13 + (level.locked ? 2 : 1),
			        "FinalRoomDoorOverhang::updateAll");
			javaSet(data, 1, 16 * 13 + (level.locked ? 7 : 4),
			        "FinalRoomDoorOverhang::updateAll");
			if (mapAt(level, cell - 1, "FinalRoomDoorOverhang::updateAll") !=
			    Terrain::EMPTY_SP) {
				javaSet(data, 1,
				        javaGet(data, 1,
				                "FinalRoomDoorOverhang::updateAll") + 1,
				        "FinalRoomDoorOverhang::updateAll");
			} else if (mapAt(level, cell + 1,
			                 "FinalRoomDoorOverhang::updateAll") !=
			           Terrain::EMPTY_SP) {
				javaSet(data, 1,
				        javaGet(data, 1,
				                "FinalRoomDoorOverhang::updateAll") + 2,
				        "FinalRoomDoorOverhang::updateAll");
			}
		}
	}
}

const char* VaultFinalRoom::FinalRoomDoorOverhang::javaClassName() const {
	return kFinalRoomDoorOverhangName;
}

// ---------------------------------------------------------------------------
// VaultTreasure (:619-683)
// ---------------------------------------------------------------------------

// Java's instance initializer (:621-623): texture = CITY_QUEST (unported).
VaultFinalRoom::VaultTreasure::VaultTreasure() = default;

// Java: @Override public Tilemap create() (:625-663)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
VaultFinalRoom::VaultTreasure::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();

	Level& level = levelOrThrow("VaultTreasure::create");
	const int w = level.width();

	// Java: int[] data = new int[tileW*tileH];
	if (tileW < 0 || tileH < 0) {
		spd::throwJavaException("NegativeArraySizeException",
		                        "VaultTreasure::create: tileW=%d tileH=%d",
		                        tileW, tileH);
	}
	std::vector<int> data(static_cast<size_t>(tileW) *
	                          static_cast<size_t>(tileH),
	                      0);
	// up to five banners, which we place unless there's a door
	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		javaSet(data, i, -1, "VaultTreasure::create");
		if (i < tileW) {
			if (i == 0) {
				javaSet(data, i, 5 * 16 + 4, "VaultTreasure::create");
			}
			if (i == tileW - 1) {
				javaSet(data, i, 5 * 16 + 3, "VaultTreasure::create");
			}
		} else {
			int cell = tileX + w * tileY;
			cell += i % tileW + (i / tileW) * w;
			if (mapAt(level, cell, "VaultTreasure::create") ==
			    Terrain::PEDESTAL) {
				javaSet(data, i, 7 * 16 + 3, "VaultTreasure::create");
			} else if (mapAt(level, cell - w, "VaultTreasure::create") ==
			               Terrain::WALL ||
			           mapAt(level, cell - w, "VaultTreasure::create") ==
			               Terrain::WALL_DECO) {
				javaSet(data, i, 6 * 16 + 2, "VaultTreasure::create");
				if (mapAt(level, cell + 1, "VaultTreasure::create") ==
				    Terrain::WALL) {
					javaSet(data, i,
					        javaGet(data, i, "VaultTreasure::create") + 1,
					        "VaultTreasure::create");
				} else if (mapAt(level, cell - 1,
				                 "VaultTreasure::create") == Terrain::WALL) {
					javaSet(data, i,
					        javaGet(data, i, "VaultTreasure::create") + 2,
					        "VaultTreasure::create");
				}
			} else {
				if (mapAt(level, cell + 1, "VaultTreasure::create") ==
				    Terrain::WALL) {
					javaSet(data, i, 6 * 16 + 0, "VaultTreasure::create");
				} else if (mapAt(level, cell - 1,
				                 "VaultTreasure::create") == Terrain::WALL) {
					javaSet(data, i, 6 * 16 + 1, "VaultTreasure::create");
				} else {
					// plus 0 1 or 2
					javaSet(data, i,
					        7 * 16 +
					            varianceAt(cell, "VaultTreasure::create") /
					                34,
					        "VaultTreasure::create");
				}
			}
		}
	}
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:665-671)
spd::Ref<spd::game::com::watabou::noosa::Image>
VaultFinalRoom::VaultTreasure::image(int x, int y) {
	if (y < 1) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

// Java: @Override public String desc(int tileX, int tileY) (:673-681)
const char* VaultFinalRoom::VaultTreasure::desc(int x, int y) {
	Level& level = levelOrThrow("VaultTreasure::desc");
	const int cell = x + tileX + (y + tileY) * level.width();
	if (mapAt(level, cell, "VaultTreasure::desc") != Terrain::PEDESTAL) {
		static const messages::MessageClass kChain{kVaultTreasureName, nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "desc");
		return kText.c_str();
	} else {
		return CustomTilemap::desc(x, y);
	}
}

const char* VaultFinalRoom::VaultTreasure::javaClassName() const {
	return kVaultTreasureName;
}

namespace {

const bool kRegisteredVaultFinalRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom",
	VaultFinalRoom);

const bool kRegisteredMarkerTiles = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$MarkerTiles",
	VaultFinalRoom::MarkerTiles);

const bool kRegisteredFinalRoomDoor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$FinalRoomDoor",
	VaultFinalRoom::FinalRoomDoor);

const bool kRegisteredFinalRoomDoorOverhang = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$FinalRoomDoorOverhang",
	VaultFinalRoom::FinalRoomDoorOverhang);

const bool kRegisteredVaultTreasure = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultFinalRoom$VaultTreasure",
	VaultFinalRoom::VaultTreasure);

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
