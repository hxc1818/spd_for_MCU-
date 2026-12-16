// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel
// (SPN v4.0.3). See RegularLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LoopBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using actors::Char;
using actors::mobs::Mob;
using items::Generator;
using items::Heap;
using items::Item;
using painters::Painter;
using rooms::Room;
using rooms::standard::StandardRoom;
namespace entrance_ = rooms::standard::entrance;
namespace exit_ = rooms::standard::exit;
namespace secret_ = rooms::secret;
namespace special_ = rooms::special;

namespace {

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

[[noreturn]] void unportedClass(const char* javaName) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not ported; the Java call site cannot be reproduced", javaName);
}

constexpr const char* kPitRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom";
constexpr const char* kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RegularLevel: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

bool boolAt(const BoolArray& a, int i) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RegularLevel: boolean index %d, length %d", i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

}  // namespace

// Java: @Override protected boolean build() (:105-123)
bool RegularLevel::build() {
	builder_ = builder();

	RoomList initialRooms = initRooms();
	Random::shuffle(initialRooms.vec());

	do {
		for (const RoomRef& r : initialRooms) {
			r->neigbours.clear();
			r->connected.clear();
		}
		RoomList candidate = initialRooms;
		if (builder_->build(candidate)) {
			rooms_ = candidate;
			break;
		}
	} while (true);

	// Java: return painter().paint(this, rooms);
	// The painter shuffles the room list (Java mutates this.rooms). We hand it
	// a raw-pointer view and copy the resulting order back.
	spd::ArrayList<Room*> rawRooms;
	for (const RoomRef& r : rooms_) rawRooms.add(r.get());

	const bool painted = painter()->paint(*this, rawRooms);

	RoomList reordered;
	for (Room* raw : rawRooms) {
		bool found = false;
		for (const RoomRef& r : rooms_) {
			if (r.get() == raw) {
				reordered.add(r);
				found = true;
				break;
			}
		}
		if (!found) {
			spd::throwJavaException(
				"ConcurrentModificationException",
				"RegularLevel::build: painter introduced a room not in rooms");
		}
	}
	rooms_ = reordered;

	return painted;
}

// Java: public ArrayList<Room> rooms() (:721-723)
RegularLevel::RoomList RegularLevel::rooms() const {
	return rooms_;
}

// Java: protected ArrayList<Room> initRooms() (:125-167)
RegularLevel::RoomList RegularLevel::initRooms() {
	RoomList initRooms;

	// Java: initRooms.add ( roomEntrance = EntranceRoom.createEntrance() );
	roomEntrance = spd::Ref<Room>(entrance_::EntranceRoom::createEntrance());
	initRooms.add(roomEntrance);
	roomExit = spd::Ref<Room>(exit_::ExitRoom::createExit());
	initRooms.add(roomExit);

	// force max standard rooms and multiple by 1.5x for large levels
	int standards = standardRooms(feeling == Feeling::LARGE);
	if (feeling == Feeling::LARGE) {
		standards = spd::Math::toInt(spd::Math::ceil(
			static_cast<double>(static_cast<float>(standards) * 1.5f)));
	}
	for (int i = 0; i < standards; i++) {
		StandardRoom* s;
		do {
			s = StandardRoom::createRoom();
		} while (!s->setSizeCat(standards - i));
		i += s->sizeFactor() - 1;
		initRooms.add(RoomRef(s));
	}

	if (Dungeon::shopOnLevel()) {
		initRooms.add(spd::makeRef<special_::ShopRoom>());
	}

	// force max special rooms and add one more for large levels
	int specials = specialRooms(feeling == Feeling::LARGE);
	if (feeling == Feeling::LARGE) {
		specials++;
	}
	special_::SpecialRoom::initForFloor();
	for (int i = 0; i < specials; i++) {
		spd::Ref<special_::SpecialRoom> s =
			special_::SpecialRoom::createRoom();
		if (s->isInstanceOf(kPitRoom)) specials++;
		initRooms.add(s);
	}

	int secrets = secret_::SecretRoom::secretsForFloor(Dungeon::depth);
	// one additional secret for secret levels
	if (feeling == Feeling::SECRETS) secrets++;
	for (int i = 0; i < secrets; i++) {
		initRooms.add(secret_::SecretRoom::createRoom());
	}

	return initRooms;
}

// Java: protected int standardRooms(boolean forceMax) (:169-171)
int RegularLevel::standardRooms(bool forceMax) {
	(void)forceMax;
	return 0;
}

// Java: protected int specialRooms(boolean forceMax) (:173-175)
int RegularLevel::specialRooms(bool forceMax) {
	(void)forceMax;
	return 0;
}

// Java: protected Builder builder() (:177-190)
spd::Ref<builders::Builder> RegularLevel::builder() {
	if (Random::Int(2) == 0) {
		// Java evaluates the two Random.Float arguments left to right; C++
		// argument order is unspecified, so the draws are hoisted.
		const float intensity = Random::Float(0.0f, 0.65f);
		const float offset = Random::Float(0.0f, 0.50f);
		spd::Ref<builders::LoopBuilder> b =
			spd::makeRef<builders::LoopBuilder>();
		b->setLoopShape(2, intensity, offset);
		return b;
	} else {
		spd::Ref<builders::FigureEightBuilder> b =
			spd::makeRef<builders::FigureEightBuilder>();
		b->setLoopShape(2, Random::Float(0.3f, 0.8f), 0.0f);
		return b;
	}
}

// Java: protected int nTraps() (:194-196)
int RegularLevel::nTraps() {
	return Random::NormalIntRange(2, 3 + (Dungeon::depth / 5));
}

// Java: protected Class<?>[] trapClasses() (:198-200)
std::vector<const spd::Class*> RegularLevel::trapClasses() {
	spd::Class* const wornDartTrap = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap");
	if (wornDartTrap == nullptr) {
		unportedClass(
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap");
	}
	return {wornDartTrap};
}

// Java: protected float[] trapChances() (:202-204)
std::vector<float> RegularLevel::trapChances() {
	return {1.0f};
}

// Java: @Override public int mobLimit() (:206-218)
int RegularLevel::mobLimit() const {
	if (Dungeon::depth <= 1) {
		if (!Statistics::amuletObtained) return 0;
		return 10;
	}

	int mobs = 3 + Dungeon::depth % 5 + Random::Int(3);
	if (feeling == Feeling::LARGE) {
		mobs = spd::Math::toInt(spd::Math::ceil(
			static_cast<double>(static_cast<float>(mobs) * 1.33f)));
	}
	return mobs;
}

// Java: @Override protected void createMobs() (:220-321)
void RegularLevel::createMobs() {
	// on floor 1, 8 pre-set mobs are created so the player can get level 2.
	const int mobsToSpawn = Dungeon::depth == 1 ? 8 : mobLimit();

	RoomList stdRooms;
	for (const RoomRef& room : rooms_) {
		if (room->isInstanceOf(StandardRoom::JAVA_CLASS_NAME)) {
			StandardRoom& sr = static_cast<StandardRoom&>(*room);
			for (int i = 0; i < sr.mobSpawnWeight(); i++) {
				stdRooms.add(room);
			}
		}
	}
	Random::shuffle(stdRooms.vec());
	size_t stdRoomIndex = 0;

	// enemies cannot be within a 8-tile FOV or 8-tile open space walk from
	// the entrance
	BoolArray entranceFOV(static_cast<size_t>(length()), 0);
	const Point c = cellToPoint(entrance());
	mechanics::ShadowCaster::castShadow(c.x, c.y, width(), entranceFOV,
	                                   losBlocking, 8);

	BoolArray entranceWalkable = BArray::not_(solid, nullptr);

	// doors within the entrance room are ignored for this walk, but doors on
	// the edge are not
	if (roomEntrance != nullptr) {
		for (int y = roomEntrance->top + 1; y < roomEntrance->bottom; y++) {
			for (int x = roomEntrance->left + 1; x < roomEntrance->right; x++) {
				const int cell = x + y * width();
				if (boolAt(passable, cell)) {
					entranceWalkable[static_cast<size_t>(cell)] = 1;
				}
			}
		}
	}

	PathFinder::buildDistanceMap(entrance(), entranceWalkable, 8);

	std::vector<spd::Ref<actors::mobs::Mob>> spawning;
	while (static_cast<int>(spawning.size()) < mobsToSpawn) {
		spd::Ref<actors::mobs::Mob> mob = createMob();
		rollForChampion(mob);
		spawning.push_back(mob);
	}

	while (!spawning.empty()) {
		spd::Ref<actors::mobs::Mob> mob = spawning.front();
		if (stdRoomIndex >= stdRooms.size()) {
			stdRoomIndex = 0;
		}
		const RoomRef roomToSpawn = stdRooms.get(static_cast<int>(stdRoomIndex++));

		int tries = 30;
		do {
			mob->pos = pointToCell(roomToSpawn->random());
			tries--;
		} while (tries >= 0 &&
		         (findMob(mob->pos) != nullptr || entranceFOV[static_cast<size_t>(mob->pos)] ||
		          PathFinder::distance[static_cast<size_t>(mob->pos)] != INT32_MAX ||
		          !passable[static_cast<size_t>(mob->pos)] ||
		          solid[static_cast<size_t>(mob->pos)] ||
		          !roomToSpawn->canPlaceCharacter(cellToPoint(mob->pos), *this) ||
		          mob->pos == exit() ||
		          traps.get(mob->pos) != nullptr || plants.get(mob->pos) != nullptr ||
		          (!openSpace[static_cast<size_t>(mob->pos)] &&
		           mob->properties().contains(actors::Char::Property::LARGE))));

		if (tries >= 0) {
			mobs.add(mob);
			spawning.erase(std::find(spawning.begin(), spawning.end(), mob));

			// chance to add a second mob to this room, except on floor 1
			if (Dungeon::depth > 1 && !spawning.empty() && Random::Int(4) == 0) {
				mob = spawning.front();

				tries = 30;
				do {
					mob->pos = pointToCell(roomToSpawn->random());
					tries--;
				} while (tries >= 0 &&
				         (findMob(mob->pos) != nullptr || entranceFOV[static_cast<size_t>(mob->pos)] ||
				          PathFinder::distance[static_cast<size_t>(mob->pos)] != INT32_MAX ||
				          !passable[static_cast<size_t>(mob->pos)] ||
				          solid[static_cast<size_t>(mob->pos)] ||
				          !roomToSpawn->canPlaceCharacter(cellToPoint(mob->pos), *this) ||
				          mob->pos == exit() ||
				          traps.get(mob->pos) != nullptr || plants.get(mob->pos) != nullptr ||
				          (!openSpace[static_cast<size_t>(mob->pos)] &&
				           mob->properties().contains(actors::Char::Property::LARGE))));

				if (tries >= 0) {
					mobs.add(mob);
					spawning.erase(std::find(spawning.begin(), spawning.end(), mob));
				}
			}
		}
	}

	for (const spd::Ref<actors::mobs::Mob>& m : mobs) {
		if (map[static_cast<size_t>(m->pos)] == Terrain::HIGH_GRASS ||
		    map[static_cast<size_t>(m->pos)] == Terrain::FURROWED_GRASS) {
			map[static_cast<size_t>(m->pos)] = Terrain::GRASS;
			losBlocking[static_cast<size_t>(m->pos)] = 0;
		}
	}
}

// Java: @Override public int randomRespawnCell( Char ch ) (:323-351)
int RegularLevel::randomRespawnCell(Char* ch) {
	int count = 0;
	int cell = -1;

	while (true) {
		if (++count > 30) {
			return -1;
		}

		const RoomRef room =
			randomRoom(StandardRoom::JAVA_CLASS_NAME);
		if (room == nullptr || room == roomEntrance) {
			continue;
		}

		cell = pointToCell(room->random(1));
		if (!boolAt(heroFOV, cell) &&
		    actors::Actor::findChar(cell) == nullptr &&
		    boolAt(passable, cell) && !boolAt(solid, cell) &&
		    (!Char::hasProp(ch, Char::Property::LARGE) ||
		     boolAt(openSpace, cell)) &&
		    room->canPlaceCharacter(cellToPoint(cell), *this) &&
		    cell != exit()) {
			return cell;
		}
	}
}

// Java: @Override public int randomDestination( Char ch ) (:353-379)
int RegularLevel::randomDestination(Char* ch) {
	int count = 0;
	int cell = -1;

	while (true) {
		if (++count > 30) {
			return -1;
		}

		const RoomRef room = *Random::element(rooms_.vec());
		if (room == nullptr) {
			continue;
		}

		spd::ArrayList<Point> points = room->charPlaceablePoints(*this);
		if (!points.isEmpty()) {
			cell = pointToCell(*Random::element(points.vec()));
			if (boolAt(passable, cell) &&
			    (!Char::hasProp(ch, Char::Property::LARGE) ||
			     boolAt(openSpace, cell))) {
				return cell;
			}
		}
	}
}

// Java: @Override protected void createItems() (:381-710)
void RegularLevel::createItems() {
	// drops 3/4/5 items 60%/30%/10% of the time
	int nItems = 3 + Random::chances(std::vector<float>{6, 3, 1});

	if (feeling == Feeling::LARGE) {
		nItems += 2;
	}

	for (int i = 0; i < nItems; i++) {
		const spd::Ref<Item> toDrop = Generator::random();
		if (toDrop == nullptr) continue;

		const int cell = randomDropCell();
		if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
		    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
			mapAt(*this, cell) = Terrain::GRASS;
			losBlocking[static_cast<size_t>(cell)] = 0;
		}

		Heap::Type type = Heap::Type::HEAP;
		switch (Random::Int(20)) {
		case 0:
			type = Heap::Type::SKELETON;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			// base mimic chance is 1/20, regular chest is 4/20, so each +1x
			// mimic spawn rate converts to a 25% chance here.
			// MimicTooth.mimicChanceMultiplier() is unported; abort BEFORE its
			// Random.Float() would be drawn.
			unportedMethod("RegularLevel::createItems (mimic chest)",
			               "MimicTooth and Mimic");
			break;
		case 5:
			if (Dungeon::depth > 1 && findMob(cell) == nullptr) {
				unportedMethod("RegularLevel::createItems (mimic)",
				               "Mimic::spawnAt");
			}
			type = Heap::Type::CHEST;
			break;
		default:
			type = Heap::Type::HEAP;
			break;
		}

		// Java's short-circuit order is load-bearing for the RNG.
		bool special = false;
		if (toDrop->isInstanceOf(kArtifact) && Random::Int(2) == 0) {
			special = true;
		} else if (toDrop->isUpgradable() &&
		           Random::Int(4 - toDrop->level()) == 0) {
			special = true;
		}

		if (special) {
			// float mimicChance = 1/10f * MimicTooth.mimicChanceMultiplier();
			// if (Dungeon.depth > 1 && Random.Float() < mimicChance && ...)
			unportedMethod("RegularLevel::createItems (special drop)",
			               "MimicTooth, GoldenMimic, GoldenKey and Heap");
		} else {
			(void)type;
			// Java: Heap dropped = drop(toDrop, cell); dropped.type = type; ...
			// Level::drop is a loud stub (Item/Heap placement not ported).
			drop(toDrop, cell);
		}
	}

	// Java (:455-472): the itemsToSpawn pass. Unreachable today because the
	// first loop always aborts above; kept for the shape.
	for (const spd::Ref<Item>& item : itemsToSpawn.vec()) {
		(void)item;
		unportedMethod("RegularLevel::createItems (itemsToSpawn)",
		               "TrinketCatalyst, GoldenKey and Heap");
	}

	// Java (:474-708): the separate-generator passes (torches, bones, dried
	// rose, cached rations, guide/lore pages, ebony mimics, spyglass and
	// exotic crystals). Every one needs unported items or documents and the
	// first push below is where the draw order would start to matter.
	Random::pushGenerator(Random::Long());
	Random::popGenerator();
	unportedMethod("RegularLevel::createItems (extra passes)",
	               "Torch, Bones, DriedRose, Documents, Mimic and trinkets");
}

// Java: @Override public int fallCell( boolean fallIntoPit ) (:786-808)
int RegularLevel::fallCell(bool fallIntoPit) {
	if (fallIntoPit) {
		for (const RoomRef& room : rooms_) {
			if (room->isInstanceOf(kPitRoom)) {
				std::vector<int> candidates;
				for (const Point& p : room->getPoints()) {
					const int cell = pointToCell(p);
					if (boolAt(passable, cell) && findMob(cell) == nullptr) {
						candidates.push_back(cell);
					}
				}

				if (!candidates.empty()) {
					return *Random::element(candidates);
				}
			}
		}
	}

	return Level::fallCell(fallIntoPit);
}

// Java: @Override public float levelExplorePercent( int depth ) (:810-903)
float RegularLevel::levelExplorePercent(int depth) {
	(void)depth;
	unportedMethod("RegularLevel::levelExplorePercent",
	               "Heap/Blob/Mob state and Notes::getRecords");
}

// Java: protected Room randomRoom( Class<? extends Room> type ) (:725-728)
RegularLevel::RoomRef RegularLevel::randomRoom(const char* javaClassName) {
	Random::shuffle(rooms_.vec());
	return room(javaClassName);
}

// Java: public Room room (Class<?extends Room> type) (:730-738)
RegularLevel::RoomRef RegularLevel::room(const char* javaClassName) {
	for (const RoomRef& r : rooms_) {
		if (r->isInstanceOf(javaClassName)) {
			return r;
		}
	}
	return nullptr;
}

// Java: public Room room( int pos ) (:740-748)
RegularLevel::RoomRef RegularLevel::room(int pos) {
	const Point p = cellToPoint(pos);
	for (const RoomRef& room : rooms_) {
		if (room->inside(p)) {
			return room;
		}
	}
	return nullptr;
}

// Java: protected int randomDropCell() (:750-752)
int RegularLevel::randomDropCell() {
	return randomDropCell(StandardRoom::JAVA_CLASS_NAME);
}

// Java: protected int randomDropCell( Class<?extends Room> roomType )
// (:754-784)
int RegularLevel::randomDropCell(const char* roomTypeName) {
	int tries = 100;
	while (tries-- > 0) {
		const RoomRef room = randomRoom(roomTypeName);
		if (room == nullptr) {
			return -1;
		}
		if (room != roomEntrance) {
			const int pos = pointToCell(room->random());
			if (boolAt(passable, pos) && !boolAt(solid, pos) && pos != exit() &&
			    heaps.get(pos) == nullptr &&
			    room->canPlaceItem(cellToPoint(pos), *this) &&
			    findMob(pos) == nullptr) {
				const spd::Ref<levels::traps::Trap> t = traps.get(pos);

				// items cannot spawn on traps which destroy items
				if (t != nullptr) {
					unportedMethod("RegularLevel::randomDropCell",
					               "Trap subclasses (BurningTrap, BlazingTrap, "
					               "ChillingTrap, FrostTrap, ExplosiveTrap, "
					               "DisintegrationTrap, PitfallTrap)");
				}
				return pos;
			}
		}
	}
	return -1;
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:905-909)
void RegularLevel::storeInBundle(spd::Bundle& bundle) const {
	Level::storeInBundle(bundle);

	std::vector<spd::Bundlable*> out;
	out.reserve(rooms_.vec().size());
	for (const RoomRef& r : rooms_) out.push_back(r.get());
	bundle.putCollection("rooms", out);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:911-925)
void RegularLevel::restoreFromBundle(spd::Bundle& bundle) {
	Level::restoreFromBundle(bundle);

	rooms_.clear();
	roomEntrance = nullptr;
	roomExit = nullptr;
	for (spd::Bundlable* b : bundle.getCollection("rooms")) {
		if (b == nullptr) continue;
		// Java's cast is to Room. With -fno-rtti the class hierarchy is not
		// available; every Room lives under levels.rooms and the registry
		// name is the only evidence. A non-room aborts instead of being cast
		// blindly (see the header note in RegularLevel.h).
		const std::string name = b->javaClassName();
		if (name.find(".levels.rooms.") == std::string::npos ||
		    name == "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
		            "Room$Door") {
			spd::throwJavaException(
				"ClassCastException",
				"RegularLevel::restoreFromBundle: %s is not a Room",
				b->javaClassName());
		}
		RoomRef r(static_cast<Room*>(b));
		r->onLevelLoad(*this);
		rooms_.add(r);
		if (r->isEntrance()) {
			roomEntrance = r;
		} else if (r->isExit()) {
			roomExit = r;
		}
	}
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
