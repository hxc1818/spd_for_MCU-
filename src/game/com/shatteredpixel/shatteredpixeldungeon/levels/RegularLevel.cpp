// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel
// (SPN v4.0.3). See RegularLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/EbonyMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Torch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SupplyRation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/DocumentPage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/GuidePage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/RegionLorePage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/CrackedSpyglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LoopBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SacrificeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StatueRoom.h"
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

// Java's Talent$CachedRationsDropped binary name (Talent.cpp's macro).
const char* const kCachedRationsDroppedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CachedRationsDropped";

// Static-archive linkage: CachedRationsDropped is reached only through
// Buff::affect's template and its dotted name, so an explicit thunk keeps its
// TU (and SPD_REGISTER_CLASS initialiser) linked in.
spd::Ref<actors::hero::talent::CachedRationsDropped> (*volatile const
	kLinkCachedRationsDropped)() = []() {
	return spd::makeRef<actors::hero::talent::CachedRationsDropped>();
};

// Java: Mimic.spawnAt(pos, EbonyMimic.class, false) (:680). The port's
// four-argument spawnAt overload is private (Mimic.h) although Java declares it
// public, so the call cannot be made from levels/. This local subclass exposes
// the protected prize hook; the call site below is Mimic::spawnAt's exact
// construction/placement/prize flow for one EbonyMimic.
class EbonyMimicSpawn : public actors::mobs::EbonyMimic {
public:
	void generatePrizeForSpawn(bool useDecks) { generatePrize(useDecks); }
};

// Java: private static Map<Document, Dungeon.LimitedDrops> limitedDocs
// (:710-720), the one-shot drop counter per lore document. A switch is all
// the lore-page block needs; null is Java's absent key.
Dungeon::LimitedDrops* limitedDocFor(journal::Document::Type doc) {
	switch (doc) {
	case journal::Document::SEWERS_GUARD:
		return &Dungeon::LimitedDrops::LORE_SEWERS;
	case journal::Document::PRISON_WARDEN:
		return &Dungeon::LimitedDrops::LORE_PRISON;
	case journal::Document::CAVES_EXPLORER:
		return &Dungeon::LimitedDrops::LORE_CAVES;
	case journal::Document::CITY_WARLOCK:
		return &Dungeon::LimitedDrops::LORE_CITY;
	case journal::Document::HALLS_KING:
		return &Dungeon::LimitedDrops::LORE_HALLS;
	default:
		return nullptr;
	}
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

// levelExplorePercent()'s -fno-rtti type tests. Each name list is every Java
// class the corresponding `instanceof` accepts in the pinned tree; a new
// subclass must be added here (the SacrificialFire.cpp convention).
constexpr const char* kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
constexpr const char* kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
constexpr const char* kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
constexpr const char* kEbonyMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic";
constexpr const char* kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
constexpr const char* kArmoredStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";
constexpr const char* kGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$"
	"Guardian";
constexpr const char* kKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.Key";
constexpr const char* kCrystalKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey";

bool isMimicName(const char* name) {
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0 ||
	       std::strcmp(name, kEbonyMimic) == 0;
}

bool isStatueName(const char* name) {
	return std::strcmp(name, kStatue) == 0 ||
	       std::strcmp(name, kArmoredStatue) == 0 ||
	       std::strcmp(name, kGuardian) == 0;
}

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
			// mimic spawn rate converts to a 25% chance here
			if (Random::Float() <
			        (items::trinkets::MimicTooth::mimicChanceMultiplier() -
			         1.0f) /
			            4.0f &&
			    findMob(cell) == nullptr) {
				mobs.add(spd::Ref<Mob>(
					actors::mobs::Mimic::spawnAt(cell, {toDrop})));
				continue;
			}
			type = Heap::Type::CHEST;
			break;
		case 5:
			if (Dungeon::depth > 1 && findMob(cell) == nullptr) {
				mobs.add(spd::Ref<Mob>(
					actors::mobs::Mimic::spawnAt(cell, {toDrop})));
				continue;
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
			const float mimicChance =
				(1 / 10.0f) * items::trinkets::MimicTooth::mimicChanceMultiplier();
			if (Dungeon::depth > 1 && Random::Float() < mimicChance &&
			    findMob(cell) == nullptr) {
				mobs.add(spd::Ref<Mob>(actors::mobs::Mimic::spawnAt(
					cell,
					"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
					"GoldenMimic",
					{toDrop})));
			} else {
				const spd::Ref<Heap> dropped = drop(toDrop, cell);
				// Java compares identity: heaps.get(cell) == dropped.
				if (heaps.get(cell) == dropped) {
					dropped->type = Heap::Type::LOCKED_CHEST;
					addItemToSpawn(spd::Ref<Item>(
						spd::makeRef<items::keys::GoldenKey>(Dungeon::depth)));
				}
			}
		} else {
			const spd::Ref<Heap> dropped = drop(toDrop, cell);
			dropped->type = type;
			if (type == Heap::Type::SKELETON) {
				dropped->setHauntedIfCursed();
			}
		}
	}

	// Java (:455-472): drop everything the generation prelude put aside.
	for (const spd::Ref<Item>& item : itemsToSpawn.vec()) {
		const int cell = randomDropCell();
		if (item->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
				"TrinketCatalyst")) {
			drop(item, cell)->type = Heap::Type::LOCKED_CHEST;
			const int keyCell = randomDropCell();
			drop(spd::Ref<Item>(
					 spd::makeRef<items::keys::GoldenKey>(Dungeon::depth)),
			     keyCell)
				->type = Heap::Type::HEAP;
			if (mapAt(*this, keyCell) == Terrain::HIGH_GRASS ||
			    mapAt(*this, keyCell) == Terrain::FURROWED_GRASS) {
				mapAt(*this, keyCell) = Terrain::GRASS;
				losBlocking[static_cast<size_t>(keyCell)] = 0;
			}
		} else {
			drop(item, cell)->type = Heap::Type::HEAP;
		}
		if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
		    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
			mapAt(*this, cell) = Terrain::GRASS;
			losBlocking[static_cast<size_t>(cell)] = 0;
		}
	}

	// Java (:474-708): separate generators so held items, meta progress and
	// talents cannot affect levelgen.

	// torches (DARKNESS challenge).
	Random::pushGenerator(Random::Long());
	if (Dungeon::isChallenged(Challenges::DARKNESS)) {
		int cell = randomDropCell();
		if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
		    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
			mapAt(*this, cell) = Terrain::GRASS;
			losBlocking[static_cast<size_t>(cell)] = 0;
		}
		drop(spd::makeRef<items::Torch>(), cell);
		// add a second torch to help with the larger floor
		if (feeling == Feeling::LARGE) {
			cell = randomDropCell();
			if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
			    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
				mapAt(*this, cell) = Terrain::GRASS;
				losBlocking[static_cast<size_t>(cell)] = 0;
			}
			drop(spd::makeRef<items::Torch>(), cell);
		}
	}
	Random::popGenerator();

	// bones
	Random::pushGenerator(Random::Long());
	{
		const std::optional<spd::ArrayList<spd::Ref<Item>>> bonesItems =
			Bones::get();
		if (bonesItems.has_value()) {
			const int cell = randomDropCell();
			if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
			    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
				mapAt(*this, cell) = Terrain::GRASS;
				losBlocking[static_cast<size_t>(cell)] = 0;
			}
			for (const spd::Ref<Item>& i : bonesItems->vec()) {
				drop(i, cell)->setHauntedIfCursed().type =
					Heap::Type::REMAINS;
			}
		}
	}
	Random::popGenerator();

	// dried rose petals
	Random::pushGenerator(Random::Long());
	{
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"RegularLevel::createItems: Dungeon.hero is null "
				"(RegularLevel.java:512)");
		}
		const spd::Ref<Item> roseItem = Dungeon::hero->belongings.getItem(
			"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
			"DriedRose");
		// Java: if (rose != null && rose.isIdentified() && !rose.cursed &&
		//           Ghost.Quest.completed()){
		if (roseItem != nullptr) {
			// The exact-name match proves the dynamic type, so the downcast
			// is Java's cast.
			auto* const rose =
				static_cast<items::artifacts::DriedRose*>(roseItem.get());
			if (rose->isIdentified() && !rose->cursed &&
			    actors::mobs::npcs::Ghost::Quest::completed()) {
				// aim to drop 1 petal every 2 floors
				const int petalsNeeded = static_cast<int>(std::ceil(
					static_cast<float>((Dungeon::depth / 2) -
					                   rose->droppedPetals) /
					3.0f));

				for (int i = 1; i <= petalsNeeded; i++) {
					// the player may miss a single petal and still max their
					// rose.
					if (rose->droppedPetals < 11) {
						const spd::Ref<Item> item =
							spd::makeRef<items::artifacts::DriedRose::Petal>();
						const int cell = randomDropCell();
						drop(item, cell)->type = Heap::Type::HEAP;
						if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
						    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
							mapAt(*this, cell) = Terrain::GRASS;
							losBlocking[static_cast<size_t>(cell)] = 0;
						}
						rose->droppedPetals++;
					}
				}
			}
		}
	}
	Random::popGenerator();

	// cached rations
	Random::pushGenerator(Random::Long());
	if (Dungeon::hero->hasTalent(actors::hero::Talent::CACHED_RATIONS)) {
		// Java: Talent.CachedRationsDropped dropped =
		//           Buff.affect(Dungeon.hero,
		//                       Talent.CachedRationsDropped.class);
		(void)kLinkCachedRationsDropped;
		const spd::Ref<actors::hero::talent::CachedRationsDropped> dropped =
			actors::buffs::Buff::affect<
				actors::hero::talent::CachedRationsDropped>(
				Dungeon::hero, kCachedRationsDroppedName);
		// Java: int targetFloor = (int)(2 + dropped.count());
		//       if (dropped.count() > 4) targetFloor++;
		int targetFloor = static_cast<int>(2 + dropped->count());
		if (dropped->count() > 4) targetFloor++;
		if (Dungeon::depth >= targetFloor &&
		    dropped->count() <
		        2 + 2 * Dungeon::hero->pointsInTalent(
		                    actors::hero::Talent::CACHED_RATIONS)) {
			int cell;
			int tries = 100;
			bool valid;
			do {
				cell = randomDropCell(
					rooms::special::SpecialRoom::JAVA_CLASS_NAME);
				const RoomRef cellRoom = cell != -1 ? room(cell) : nullptr;
				valid = cell != -1 &&
				        !(cellRoom != nullptr &&
				          cellRoom->isInstanceOf(
					          rooms::secret::SecretRoom::JAVA_CLASS_NAME)) &&
				        !(cellRoom != nullptr &&
				          cellRoom->isInstanceOf(
					          rooms::special::ShopRoom::JAVA_CLASS_NAME)) &&
				        mapAt(*this, cell) != Terrain::EMPTY_SP &&
				        mapAt(*this, cell) != Terrain::WATER &&
				        mapAt(*this, cell) != Terrain::PEDESTAL;
			} while (tries-- > 0 && !valid);
			if (valid) {
				if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
				    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
					mapAt(*this, cell) = Terrain::GRASS;
					losBlocking[static_cast<size_t>(cell)] = 0;
				}
				drop(spd::makeRef<items::food::SupplyRation>(), cell)->type =
					Heap::Type::CHEST;
				dropped->countUp(2);
			}
		}
	}
	Random::popGenerator();

	// guide pages
	Random::pushGenerator(Random::Long());
	{
		const spd::ArrayList<spd::String> allPages =
			journal::Document::pageNames(journal::Document::ADVENTURERS_GUIDE);
		spd::ArrayList<spd::String> missingPages;
		for (const spd::String& page : allPages) {
			if (!journal::Document::isPageFound(
					journal::Document::ADVENTURERS_GUIDE, page)) {
				missingPages.add(page);
			}
		}

		// a total of 6 pages drop randomly, the rest are specially dropped
		// or are given at the start
		missingPages.remove(spd::String(journal::Document::GUIDE_SEARCHING));

		// chance to find a page is 0/25/50/75/100% for floors 1/2/3/4/5+
		const float dropChance = 0.25f * (Dungeon::depth - 1);
		if (!missingPages.isEmpty() && Random::Float() < dropChance) {
			const spd::Ref<items::journal::GuidePage> p =
				spd::makeRef<items::journal::GuidePage>();
			p->page(missingPages.get(0));
			const int cell = randomDropCell();
			if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
			    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
				mapAt(*this, cell) = Terrain::GRASS;
				losBlocking[static_cast<size_t>(cell)] = 0;
			}
			drop(p, cell);
		}
	}
	Random::popGenerator();

	// lore pages
	Random::pushGenerator(Random::Long());
	if (journal::Document::allPagesFound(
			journal::Document::ADVENTURERS_GUIDE)) {
		// Java: int region = 1+(Dungeon.depth-1)/5; (:596)
		const int region = 1 + (Dungeon::depth - 1) / 5;

		// Java: Document regionDoc; switch(region) { ... default: null; }
		// (:598-606) -- an empty optional IS Java's null.
		std::optional<journal::Document::Type> regionDoc;
		switch (region) {
		default:
			break;
		case 1:
			regionDoc = journal::Document::SEWERS_GUARD;
			break;
		case 2:
			regionDoc = journal::Document::PRISON_WARDEN;
			break;
		case 3:
			regionDoc = journal::Document::CAVES_EXPLORER;
			break;
		case 4:
			regionDoc = journal::Document::CITY_WARLOCK;
			break;
		case 5:
			regionDoc = journal::Document::HALLS_KING;
			break;
		}

		if (regionDoc.has_value() &&
		    !journal::Document::allPagesFound(*regionDoc)) {

			// Java: Dungeon.LimitedDrops limit = limitedDocs.get(regionDoc);
			// (:610)
			Dungeon::LimitedDrops* const limit = limitedDocFor(*regionDoc);

			// Java: if (limit == null || !limit.dropped()) (:612)
			if (limit == nullptr || !limit->dropped()) {

				float totalPages = 0;
				float pagesFound = 0;
				std::optional<spd::String> pageToDrop;
				for (const spd::String& page :
				     journal::Document::pageNames(*regionDoc)) {
					totalPages++;
					if (!journal::Document::isPageFound(*regionDoc, page)) {
						if (!pageToDrop.has_value()) {
							pageToDrop = page;
						}
					} else {
						pagesFound++;
					}
				}
				const float percentComplete = pagesFound / totalPages;

				// initial value is the first floor in a region
				int targetFloor = 5 * (region - 1) + 1;
				targetFloor += spd::Math::round(3 * percentComplete);

				// Java: if (Dungeon.depth >= targetFloor) (:634)
				if (Dungeon::depth >= targetFloor) {
					// !allPagesFound() guarantees a missing page in Java, so
					// pageToDrop is never null there; refuse instead of
					// dereferencing an empty optional.
					if (!pageToDrop.has_value()) {
						spd::throwJavaException(
							"NullPointerException",
							"RegularLevel::createItems (lore pages): no "
							"missing page (RegularLevel.java:635-636)");
					}
					const spd::Ref<items::journal::DocumentPage> page =
						items::journal::RegionLorePage::pageForDoc(*regionDoc);
					page->page(*pageToDrop);
					const int cell = randomDropCell();
					if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
					    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
						mapAt(*this, cell) = Terrain::GRASS;
						losBlocking[static_cast<size_t>(cell)] = 0;
					}
					drop(page, cell);
					if (limit != nullptr) limit->drop();
				}
			}
		}
	}
	Random::popGenerator();

	// ebony mimics >:)
	Random::pushGenerator(Random::Long());
	if (Random::Float() < items::trinkets::MimicTooth::ebonyMimicChance()) {
		spd::ArrayList<int> candidateCells;
		if (Random::Int(2) == 0) {
			for (const spd::Ref<Heap>& h : heaps.valueList()) {
				const RoomRef r = room(h->pos);
				if (h->type == Heap::Type::HEAP &&
				    (r == nullptr ||
				     !r->isInstanceOf(special_::SpecialRoom::JAVA_CLASS_NAME)) &&
				    findMob(h->pos) == nullptr) {
					candidateCells.add(h->pos);
				}
			}
		}

		if (candidateCells.isEmpty()) {
			if (Random::Int(5) == 0 && findMob(exit()) == nullptr) {
				candidateCells.add(exit());
			} else {
				for (int i = 0; i < length(); i++) {
					if (map[static_cast<size_t>(i)] == Terrain::DOOR &&
					    findMob(i) == nullptr) {
						candidateCells.add(i);
					}
				}
			}
		}

		// Java: int pos = Random.element(candidateCells); an empty list is
		// an ArrayIndexOutOfBoundsException there.
		if (candidateCells.isEmpty()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"RegularLevel::createItems (ebony mimic): no candidate cell");
		}
		const int pos = *Random::element(candidateCells.vec());
		// Java: mobs.add(Mimic.spawnAt(pos, EbonyMimic.class, false));
		// Mimic::spawnAt(pos, mimicType, useDecks, items) is private in the
		// port, so its exact body runs here through EbonyMimicSpawn (above).
		const spd::Ref<EbonyMimicSpawn> ebony = spd::makeRef<EbonyMimicSpawn>();
		ebony->items_.emplace();
		ebony->setLevel(Dungeon::scalingDepth());
		ebony->pos = pos;
		ebony->generatePrizeForSpawn(false);
		if (items::trinkets::MimicTooth::stealthyMimics()) {
			ebony->stealthy_ = true;
		}
		mobs.add(spd::Ref<Mob>(ebony));
	}
	Random::popGenerator();

	// extra spyglass loot
	Random::pushGenerator(Random::Long());
	{
		const int extraItems = static_cast<int>(
			Random::Float() + items::trinkets::CrackedSpyglass::extraLootChance());
		for (int i = 0; i < extraItems; i++) {
			const int cell = randomDropCell();
			if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
			    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
				mapAt(*this, cell) = Terrain::GRASS;
				losBlocking[static_cast<size_t>(cell)] = 0;
			}
			drop(Generator::randomUsingDefaults(), cell)->hidden = true;
		}
	}
	Random::popGenerator();

	// extra exotic crystals loot
	Random::pushGenerator(Random::Long());
	if (Random::Float() <
	    items::trinkets::ExoticCrystals::extraConsumableChance()) {
		const std::vector<Generator::Category> categories{
			Generator::Category::POTION, Generator::Category::SCROLL};
		const Generator::Category category = *Random::element(categories);
		const spd::Ref<Item> item = Generator::random(category);
		const int cell = randomDropCell();
		if (mapAt(*this, cell) == Terrain::HIGH_GRASS ||
		    mapAt(*this, cell) == Terrain::FURROWED_GRASS) {
			mapAt(*this, cell) = Terrain::GRASS;
			losBlocking[static_cast<size_t>(cell)] = 0;
		}
		drop(item, cell);
	}
	Random::popGenerator();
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
//
// A room counts as missed for any of: an undiscovered/openable/key-holding
// heap; magical or sacrificial fire; an undefeated levelgen statue or mimic;
// a barricade, locked door or hidden door; an unused crystal key. Score is
// 100/50/20/0% for 0/1/2/3+ missed rooms.
float RegularLevel::levelExplorePercent(int depth) {
	// A room is considered not explored if:
	spd::HashSet<RoomRef> missedRooms;

	// There are levelgen heaps which are undiscovered, in an openable
	// container, or which contain keys
	for (const spd::Ref<Heap>& h : heaps.valueList()) {
		if (h->autoExplored) continue;

		// we ignore crystal chests too as not all are openable
		if (!h->seen || (h->type != Heap::Type::HEAP &&
		                 h->type != Heap::Type::FOR_SALE &&
		                 h->type != Heap::Type::CRYSTAL_CHEST)) {
			missedRooms.add(room(h->pos));
		} else {
			for (const spd::Ref<Item>& i : h->items) {
				// Java: if (i instanceof Key)
				if (i->isInstanceOf(kKey)) {
					missedRooms.add(room(h->pos));
					break;
				}
			}
		}
	}

	// There is magical fire (blocks items) or sacrificial fire (contains
	// items) in it
	const spd::ArrayList<spd::Ref<actors::blobs::Blob>> blobValues =
		blobs.values();
	for (const spd::Ref<actors::blobs::Blob>& b : blobValues.vec()) {
		if (b->volume > 0) {
			if (std::strcmp(
					b->javaClassName(),
					"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
					"MagicalFireRoom$EternalFire") == 0) {
				missedRooms.add(room(special_::MagicalFireRoom::JAVA_CLASS_NAME));
			} else if (std::strcmp(
				           b->javaClassName(),
				           "com.shatteredpixel.shatteredpixeldungeon.actors."
				           "blobs.SacrificialFire") == 0) {
				missedRooms.add(room(special_::SacrificeRoom::JAVA_CLASS_NAME));
			}
		}
	}

	// There are undefeated statues or mimics in it
	const spd::ArrayList<spd::Ref<Mob>> mobList = mobs.toArray();
	for (const spd::Ref<Mob>& m : mobList.vec()) {
		if (m->alignment != Char::Alignment::ALLY) {
			if (isStatueName(m->javaClassName()) &&
			    static_cast<actors::mobs::Statue*>(m.get())->levelGenStatue) {
				// use room the statue came from
				missedRooms.add(room(special_::StatueRoom::JAVA_CLASS_NAME));
			} else if (isMimicName(m->javaClassName())) {
				missedRooms.add(room(m->pos));
			}
		}
	}

	// it contains a barricade, locked door (player locked doors are fine
	// though), or hidden door
	for (int i = 0; i < length(); i++) {
		if (map[static_cast<size_t>(i)] == Terrain::BARRICADE ||
		    map[static_cast<size_t>(i)] == Terrain::LOCKED_DOOR ||
		    map[static_cast<size_t>(i)] == Terrain::SECRET_DOOR) {
			// we use adjacent cells to find the room this is connected to
			// we ignore connection rooms and prefer rooms already missed
			// note that if the tile borders two non-connection rooms, it
			// only counts one
			RoomRef candidate = nullptr;
			for (const int32_t j : PathFinder::NEIGHBOURS4) {
				const RoomRef r = room(i + j);
				if (r != nullptr) {
					if (candidate == nullptr ||
					    !missedRooms.contains(candidate)) {
						candidate = r;
					}
				}
			}
			if (candidate != nullptr) {
				missedRooms.add(candidate);
			}
		}
	}

	// There are unused crystal keys for this room (only one crystal key room
	// can be on each floor). We ignore regular and golden keys as earlier
	// checks would have already caught them.
	const spd::Class* const keyRecord = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord");
	const spd::ArrayList<spd::Ref<journal::Notes::Record>> keyRecords =
		journal::Notes::getRecords(keyRecord);
	for (const spd::Ref<journal::Notes::Record>& rec : keyRecords) {
		auto* const keyRec =
			static_cast<journal::Notes::KeyRecord*>(rec.get());
		if (keyRec->depth() == depth &&
		    keyRec->type() == spd::findClass(kCrystalKey)) {
			for (const RoomRef& r : rooms()) {
				const spd::Class* const roomClass =
					spd::findClass(r->javaClassName());
				bool crystalSpecial = false;
				for (const spd::Class* const special :
				     special_::SpecialRoom::crystalKeySpecials()) {
					if (roomClass != nullptr && special == roomClass) {
						crystalSpecial = true;
						break;
					}
				}
				if (crystalSpecial) {
					missedRooms.add(r);
				}
			}
		}
	}

	// Note that it is NOT required for the player to see every tile or
	// discover every trap.

	// score is reduced by 50%/30%/20% for each room missed
	// at 3 rooms missed this gives a score of 0 for the floor.
	switch (missedRooms.size()) {
	case 0:
		return 1.0f;
	case 1:
		return 0.5f;
	case 2:
		return 0.2f;
	default:
		return 0.0f;
	}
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
					static constexpr const char* kItemDestroyingTraps[] = {
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.BurningTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.BlazingTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.ChillingTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.FrostTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.ExplosiveTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.DisintegrationTrap",
					    "com.shatteredpixel.shatteredpixeldungeon.levels."
					    "traps.PitfallTrap"};
					bool destroysItems = false;
					for (const char* trapName : kItemDestroyingTraps) {
						if (t->isInstanceOf(trapName)) {
							destroysItems = true;
							break;
						}
					}
					if (destroysItems) {
						continue;
					}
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
