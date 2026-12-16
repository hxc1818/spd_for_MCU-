// Headless test for the SpecialRoom / SecretRoom base classes.
//
// WHAT THIS PINS
//   * SpecialRoom's geometry (5..10), one connection per direction, the
//     cached entrance Door and its Bundle round-trip.
//   * The -fno-rtti isInstanceOf chain: SpecialRoom is a Room, SecretRoom is
//     both a SpecialRoom and a Room, and a plain special is not a secret.
//   * initForRun's exact random replay (Java shuffle + consumable-first
//     interleave), initForFloor's laboratory insertion and LimitedDrops
//     counter, and createRoom's queue rotation / crystal-key / potion-room
//     de-duplication through the C++ factory table.
//   * resetPitRoom and the WeakFloorRoom -> next-floor PitRoom hand-off.
//   * SecretRoom's per-region budget (exact replay of the five base chances),
//     the per-floor split, queue rotation, and the save/restore of both the
//     secret queue and the region counters.
//
// The concrete special/secret rooms are ported; createRoom() is exercised
// with factory stand-ins registered through the documented C++ seam so the
// selection logic is isolated from the concrete rooms' paint bodies. No gtest:
// plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace special = rooms::special;
namespace secret = rooms::secret;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

constexpr const char* kPitName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom";
constexpr const char* kLabName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"LaboratoryRoom";
constexpr const char* kWeakFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom";
constexpr const char* kCryptName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CryptRoom";
constexpr const char* kGardenName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.GardenRoom";
constexpr const char* kCrystalVaultName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalVaultRoom";
constexpr const char* kCrystalChoiceName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalChoiceRoom";
constexpr const char* kCrystalPathName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalPathRoom";
constexpr const char* kPoolName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom";
constexpr const char* kSentryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom";
constexpr const char* kStorageName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StorageRoom";
constexpr const char* kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ToxicGasRoom";
constexpr const char* kMagicalFireName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom";
constexpr const char* kTrapsName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom";

constexpr const char* kSecretGardenName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretGardenRoom";
constexpr const char* kSecretWellName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretWellRoom";
constexpr const char* kSecretHoardName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoardRoom";

constexpr const char* kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";
constexpr const char* kFakeSpecialName = "com.testrooms.FakeSpecialRoom";
constexpr const char* kFakeSecretName = "com.testrooms.FakeSecretRoom";

// Java's tables, verbatim (SpecialRoom.java:83-104).
const char* const kEquipNames[9] = {
	kWeakFloorName,
	kCryptName,
	kPoolName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ArmoryRoom",
	kSentryName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom",
	kCrystalVaultName,
	kCrystalChoiceName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SacrificeRoom",
};
const char* const kConsumableNames[10] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"RunestoneRoom",
	kGardenName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LibraryRoom",
	kStorageName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TreasuryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicWellRoom",
	kToxicGasName,
	kMagicalFireName,
	kTrapsName,
	kCrystalPathName,
};
const char* const kSecretNames[12] = {
	kSecretGardenName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLaboratoryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLibraryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLarderRoom",
	kSecretWellName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretRunestoneRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretArtilleryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretChestChasmRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoneypotRoom",
	kSecretHoardName,
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretMazeRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretSummoningRoom",
};

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

// RAII seed: reset to one pushed generator, pop on exit.
struct Seeded {
	explicit Seeded(int64_t seed) {
		Random::resetGenerators();
		Random::pushGenerator(seed);
	}
	~Seeded() { Random::popGenerator(); }
	Seeded(const Seeded&) = delete;
	Seeded& operator=(const Seeded&) = delete;
};

// Find a seed whose first chances({6,3,1}) draw is `want`.
int64_t seedForChanceIndex(int want) {
	const float weights[] = {6, 3, 1};
	for (int64_t s = 1;; s++) {
		Random::resetGenerators();
		Random::pushGenerator(s);
		const int index = Random::chances(weights, 3);
		Random::popGenerator();
		if (index == want) return s;
	}
}

// ------------------------------------------------------------ fake rooms

class FakeSpecialRoom : public special::SpecialRoom {
public:
	explicit FakeSpecialRoom(const char* name) : name_(name) {}
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

class FakeSecretRoom : public secret::SecretRoom {
public:
	explicit FakeSecretRoom(const char* name) : name_(name) {}
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

#define FAKE_SPECIAL(CLASS, NAME)              \
	class CLASS : public FakeSpecialRoom {     \
	public:                                    \
		CLASS() : FakeSpecialRoom(NAME) {}      \
	}

#define FAKE_SECRET(CLASS, NAME)               \
	class CLASS : public FakeSecretRoom {      \
	public:                                    \
		CLASS() : FakeSecretRoom(NAME) {}       \
	}

FAKE_SPECIAL(FakePitRoom, kPitName);
FAKE_SPECIAL(FakeLabRoom, kLabName);
FAKE_SPECIAL(FakeWeakFloorRoom, kWeakFloorName);
FAKE_SPECIAL(FakeCryptRoom, kCryptName);
FAKE_SPECIAL(FakeGardenRoom, kGardenName);
FAKE_SPECIAL(FakeCrystalVaultRoom, kCrystalVaultName);
FAKE_SPECIAL(FakeCrystalChoiceRoom, kCrystalChoiceName);
FAKE_SPECIAL(FakeCrystalPathRoom, kCrystalPathName);
FAKE_SPECIAL(FakePoolRoom, kPoolName);
FAKE_SPECIAL(FakeSentryRoom, kSentryName);
FAKE_SPECIAL(FakeStorageRoom, kStorageName);
FAKE_SPECIAL(FakeToxicGasRoom, kToxicGasName);
FAKE_SPECIAL(FakeMagicalFireRoom, kMagicalFireName);
FAKE_SPECIAL(FakeTrapsRoom, kTrapsName);

FAKE_SECRET(FakeSecretGardenRoom, kSecretGardenName);
FAKE_SECRET(FakeSecretWellRoom, kSecretWellName);
FAKE_SECRET(FakeSecretHoardRoom, kSecretHoardName);

template <class T>
void registerFake(const char* name) {
	const bool ok = special::SpecialRoom::registerRoomFactory(
		name, []() -> special::SpecialRoom* { return new T(); });
	check(ok, std::string("factory registered for ") + name);
}

void registerAllFakes() {
	special::SpecialRoom::clearRoomFactoriesForTest();
	registerFake<FakePitRoom>(kPitName);
	registerFake<FakeLabRoom>(kLabName);
	registerFake<FakeWeakFloorRoom>(kWeakFloorName);
	registerFake<FakeCryptRoom>(kCryptName);
	registerFake<FakeGardenRoom>(kGardenName);
	registerFake<FakeCrystalVaultRoom>(kCrystalVaultName);
	registerFake<FakeCrystalChoiceRoom>(kCrystalChoiceName);
	registerFake<FakeCrystalPathRoom>(kCrystalPathName);
	registerFake<FakePoolRoom>(kPoolName);
	registerFake<FakeSentryRoom>(kSentryName);
	registerFake<FakeStorageRoom>(kStorageName);
	registerFake<FakeToxicGasRoom>(kToxicGasName);
	registerFake<FakeMagicalFireRoom>(kMagicalFireName);
	registerFake<FakeTrapsRoom>(kTrapsName);
	registerFake<FakeSecretGardenRoom>(kSecretGardenName);
	registerFake<FakeSecretWellRoom>(kSecretWellName);
	registerFake<FakeSecretHoardRoom>(kSecretHoardName);
}

const spd::Class* cls(const char* name) {
	const spd::Class* c = spd::findClass(name);
	check(c != nullptr, std::string("registry has ") + name);
	return c;
}

bool sameNames(const spd::ArrayList<const spd::Class*>& list,
               const std::vector<const char*>& expected) {
	if (list.size() != static_cast<int>(expected.size())) return false;
	for (int i = 0; i < list.size(); i++) {
		if (std::strcmp(list.get(i)->name, expected[static_cast<size_t>(i)]) !=
		    0) {
			return false;
		}
	}
	return true;
}

// Compares names as strings, not as the pointers the registry happens to
// return (identity is stable, but the test should not depend on that).
bool sameNameVectors(const std::vector<const char*>& a,
                     const std::vector<const char*>& b) {
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); i++) {
		if (std::strcmp(a[i], b[i]) != 0) return false;
	}
	return true;
}

// ------------------------------------------------------------------ tests

void testGeometryAndInstanceOf() {
	FakeSpecialRoom s(kFakeSpecialName);
	checkEq(s.minWidth(), 5, "SpecialRoom minWidth");
	checkEq(s.maxWidth(), 10, "SpecialRoom maxWidth");
	checkEq(s.minHeight(), 5, "SpecialRoom minHeight");
	checkEq(s.maxHeight(), 10, "SpecialRoom maxHeight");
	checkEq(s.maxConnections(rooms::Room::ALL), 1, "maxConnections(ALL)");
	checkEq(s.maxConnections(rooms::Room::LEFT), 1, "maxConnections(LEFT)");
	checkEq(s.maxConnections(rooms::Room::TOP), 1, "maxConnections(TOP)");
	checkEq(s.maxConnections(rooms::Room::RIGHT), 1, "maxConnections(RIGHT)");
	checkEq(s.maxConnections(rooms::Room::BOTTOM), 1,
	        "maxConnections(BOTTOM)");

	check(s.isInstanceOf(special::SpecialRoom::JAVA_CLASS_NAME),
	      "special is a SpecialRoom");
	check(s.isInstanceOf(kRoomName), "special is a Room");
	check(!s.isInstanceOf(secret::SecretRoom::JAVA_CLASS_NAME),
	      "special is not a SecretRoom");

	FakeSecretRoom sec(kFakeSecretName);
	check(sec.isInstanceOf(secret::SecretRoom::JAVA_CLASS_NAME),
	      "secret is a SecretRoom");
	check(sec.isInstanceOf(special::SpecialRoom::JAVA_CLASS_NAME),
	      "secret is a SpecialRoom");
	check(sec.isInstanceOf(kRoomName), "secret is a Room");

	// Java's public CRYSTAL_KEY_SPECIALS table.
	const spd::ArrayList<const spd::Class*> crystal =
		special::SpecialRoom::crystalKeySpecials();
	checkEq(crystal.size(), 4, "four crystal-key specials");
	check(crystal.contains(cls(kPitName)), "pit is a crystal-key special");
	check(crystal.contains(cls(kCrystalVaultName)),
	      "crystal vault is a crystal-key special");
	check(crystal.contains(cls(kCrystalChoiceName)),
	      "crystal choice is a crystal-key special");
	check(crystal.contains(cls(kCrystalPathName)),
	      "crystal path is a crystal-key special");
}

void testEntrance() {
	FakeSpecialRoom room(kFakeSpecialName);
	check(room.entrance() == nullptr, "no connection -> null entrance");

	FakeSpecialRoom peer(kFakeSpecialName);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(4, 5);
	room.connected.put(&peer, door);
	check(room.entrance() == door, "entrance is the first connected door");
	room.connected.clear();
	check(room.entrance() == door, "entrance is cached like Java");
}

void testEntranceBundle() {
	FakeSpecialRoom room(kFakeSpecialName);
	room.set(1, 2, 6, 7);
	FakeSpecialRoom peer(kFakeSpecialName);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(3, 4);
	door->set(rooms::Room::Door::Type::REGULAR);
	room.connected.put(&peer, door);

	spd::Bundle bundle;
	room.storeInBundle(bundle);
	check(bundle.contains("entrance"), "entrance is stored");

	FakeSpecialRoom restored(kFakeSpecialName);
	restored.restoreFromBundle(bundle);
	checkEq(restored.left, 1, "room left round-trip");
	checkEq(restored.top, 2, "room top round-trip");
	checkEq(restored.right, 6, "room right round-trip");
	checkEq(restored.bottom, 7, "room bottom round-trip");
	check(restored.entrance() != nullptr, "entrance restored");
	checkEq(restored.entrance()->x, 3, "entrance x");
	checkEq(restored.entrance()->y, 4, "entrance y");
	check(restored.entrance()->type == rooms::Room::Door::Type::REGULAR,
	      "entrance type");

	FakeSpecialRoom noEntrance(kFakeSpecialName);
	spd::Bundle empty;
	noEntrance.storeInBundle(empty);
	check(!empty.contains("entrance"), "null entrance writes no key");
	FakeSpecialRoom restoredEmpty(kFakeSpecialName);
	restoredEmpty.restoreFromBundle(empty);
	check(restoredEmpty.entrance() == nullptr, "missing entrance stays null");
}

void testSpecialInitForRun() {
	const int64_t seed = 0x5EED;
	{
		Seeded s(seed);
		special::SpecialRoom::initForRun();
	}

	std::vector<const char*> actual;
	for (const spd::Class* c : special::SpecialRoom::runSpecials) {
		actual.push_back(c->name);
	}
	checkEq(static_cast<long long>(actual.size()), 19,
	        "runSpecials has 19 entries");
	for (size_t i = 0; i < actual.size(); i++) {
		for (size_t j = i + 1; j < actual.size(); j++) {
			check(std::strcmp(actual[i], actual[j]) != 0,
			      "runSpecials entries are unique");
		}
	}

	// Manual replay of the Java algorithm under the same seed.
	Seeded s(seed);
	std::vector<const spd::Class*> equip;
	std::vector<const spd::Class*> cons;
	for (const char* n : kEquipNames) equip.push_back(cls(n));
	for (const char* n : kConsumableNames) cons.push_back(cls(n));
	Random::shuffle(equip);
	Random::shuffle(cons);
	std::vector<const char*> expected;
	expected.push_back(cons[0]->name);
	cons.erase(cons.begin());
	while (!equip.empty() || !cons.empty()) {
		if (!equip.empty()) {
			expected.push_back(equip[0]->name);
			equip.erase(equip.begin());
		}
		if (!cons.empty()) {
			expected.push_back(cons[0]->name);
			cons.erase(cons.begin());
		}
	}
	check(sameNameVectors(actual, expected),
	      "initForRun replays Java's shuffle/interleave");

	bool firstIsConsumable = false;
	for (const char* n : kConsumableNames) {
		if (std::strcmp(actual[0], n) == 0) firstIsConsumable = true;
	}
	check(firstIsConsumable, "first run special is a consumable room");
}

void testSpecialInitForFloor() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	const int oldLab = spdn::Dungeon::LimitedDrops::LAB_ROOM.count;

	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = 0;
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kWeakFloorName));
	special::SpecialRoom::runSpecials.add(cls(kCryptName));

	spdn::Dungeon::depth = 1;
	special::SpecialRoom::initForFloor();
	checkEq(special::SpecialRoom::floorSpecials.size(), 2,
	        "initForFloor copies runSpecials");
	check(special::SpecialRoom::floorSpecials.get(0) ==
	          special::SpecialRoom::runSpecials.get(0),
	      "initForFloor keeps order without a lab room");
	checkEq(spdn::Dungeon::LimitedDrops::LAB_ROOM.count, 0,
	        "no lab counter on floor 1");

	spdn::Dungeon::depth = 4;  // lab floor: always needed once per region
	special::SpecialRoom::initForFloor();
	checkEq(special::SpecialRoom::floorSpecials.size(), 3,
	        "lab room is added");
	check(special::SpecialRoom::floorSpecials.get(0) == cls(kLabName),
	      "lab room is inserted at the front");
	checkEq(spdn::Dungeon::LimitedDrops::LAB_ROOM.count, 1,
	        "lab counter incremented");

	special::SpecialRoom::initForFloor();
	checkEq(special::SpecialRoom::floorSpecials.size(), 2,
	        "lab room is not added twice");
	checkEq(spdn::Dungeon::LimitedDrops::LAB_ROOM.count, 1,
	        "lab counter unchanged on the second call");

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = oldLab;
}

void testSpecialCreateRoom() {
	spdn::Dungeon::depth = 1;

	// Normal selection rotates the run queue and empties the floor queue.
	special::SpecialRoom::initForRun();  // also resets pitNeededDepth
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kCryptName));
	special::SpecialRoom::runSpecials.add(cls(kGardenName));
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kCryptName));
	{
		Seeded s(1234);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kCryptName) == 0,
		      "createRoom returns the selected special");
	}
	checkEq(special::SpecialRoom::floorSpecials.size(), 0,
	        "selected room leaves the floor queue");
	checkEq(special::SpecialRoom::runSpecials.size(), 2,
	        "run queue keeps its size");
	check(std::strcmp(special::SpecialRoom::runSpecials.get(0)->name,
	                  kGardenName) == 0,
	      "selected class moves to the end of the run queue");

	// Crystal-key rooms are de-duplicated when one is used.
	special::SpecialRoom::initForRun();
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kCrystalVaultName));
	special::SpecialRoom::runSpecials.add(cls(kGardenName));
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kCrystalVaultName));
	special::SpecialRoom::floorSpecials.add(cls(kPitName));
	special::SpecialRoom::floorSpecials.add(cls(kCrystalChoiceName));
	special::SpecialRoom::floorSpecials.add(cls(kCrystalPathName));
	special::SpecialRoom::floorSpecials.add(cls(kPoolName));
	special::SpecialRoom::floorSpecials.add(cls(kSentryName));
	{
		Seeded s(seedForChanceIndex(0));
		special::SpecialRoom::createRoom();
	}
	check(!special::SpecialRoom::floorSpecials.contains(cls(kPitName)),
	      "crystal vault removes pit room");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kCrystalChoiceName)),
	      "crystal vault removes crystal choice");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kCrystalPathName)),
	      "crystal vault removes crystal path");
	check(special::SpecialRoom::floorSpecials.contains(cls(kPoolName)),
	      "crystal vault keeps potion rooms");
	check(special::SpecialRoom::floorSpecials.contains(cls(kSentryName)),
	      "crystal vault keeps the second potion room");

	// Potion-spawning rooms are de-duplicated when one is used.
	special::SpecialRoom::initForRun();
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kPoolName));
	special::SpecialRoom::runSpecials.add(cls(kGardenName));
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kPoolName));
	special::SpecialRoom::floorSpecials.add(cls(kSentryName));
	special::SpecialRoom::floorSpecials.add(cls(kStorageName));
	special::SpecialRoom::floorSpecials.add(cls(kToxicGasName));
	special::SpecialRoom::floorSpecials.add(cls(kMagicalFireName));
	special::SpecialRoom::floorSpecials.add(cls(kTrapsName));
	special::SpecialRoom::floorSpecials.add(cls(kCrystalVaultName));
	{
		Seeded s(seedForChanceIndex(0));
		special::SpecialRoom::createRoom();
	}
	check(!special::SpecialRoom::floorSpecials.contains(cls(kSentryName)),
	      "pool room removes sentry");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kStorageName)),
	      "pool room removes storage");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kToxicGasName)),
	      "pool room removes toxic gas");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kMagicalFireName)),
	      "pool room removes magical fire");
	check(!special::SpecialRoom::floorSpecials.contains(cls(kTrapsName)),
	      "pool room removes traps");
	check(special::SpecialRoom::floorSpecials.contains(cls(kCrystalVaultName)),
	      "pool room keeps crystal vault");

	// The laboratory queue entry wins the next floor.
	spdn::Dungeon::depth = 4;
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = 0;
	special::SpecialRoom::initForRun();
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kGardenName));
	special::SpecialRoom::initForFloor();
	{
		Seeded s(99);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kLabName) == 0,
		      "createRoom returns the laboratory room");
	}
	checkEq(special::SpecialRoom::floorSpecials.size(), 1,
	        "laboratory leaves the floor queue");
	check(std::strcmp(special::SpecialRoom::floorSpecials.get(0)->name,
	                  kGardenName) == 0,
	      "laboratory leaves the rest of the queue");
	checkEq(spdn::Dungeon::LimitedDrops::LAB_ROOM.count, 1,
	        "laboratory use keeps the counter");
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = 0;

	// WeakFloorRoom arms the pit for the next floor; the pit branch wins
	// there and disarms itself.
	spdn::Dungeon::depth = 3;
	special::SpecialRoom::initForRun();
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kWeakFloorName));
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kWeakFloorName));
	{
		Seeded s(7);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kWeakFloorName) == 0,
		      "weak floor room selected");
	}
	spdn::Dungeon::depth = 4;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(8);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kPitName) == 0,
		      "next floor is the pit room");
	}
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(9);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kGardenName) == 0,
		      "pit is disarmed after use");
	}

	// resetPitRoom only clears the matching depth.
	spdn::Dungeon::depth = 3;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kWeakFloorName));
	{
		Seeded s(10);
		special::SpecialRoom::createRoom();  // arms pit at depth 4
	}
	special::SpecialRoom::resetPitRoom(3);  // wrong depth: no effect
	spdn::Dungeon::depth = 4;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(11);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kPitName) == 0,
		      "wrong-depth resetPitRoom keeps the pit");
	}

	spdn::Dungeon::depth = 3;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kWeakFloorName));
	{
		Seeded s(12);
		special::SpecialRoom::createRoom();  // arms pit at depth 4
	}
	special::SpecialRoom::resetPitRoom(4);
	spdn::Dungeon::depth = 4;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(13);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kGardenName) == 0,
		      "matching resetPitRoom disarms the pit");
	}

	// On the floor before a boss level WeakFloorRoom is dropped first.
	spdn::Dungeon::depth = 4;  // bossLevel(5) is true
	special::SpecialRoom::initForRun();
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kWeakFloorName));
	special::SpecialRoom::runSpecials.add(cls(kGardenName));
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kWeakFloorName));
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(seedForChanceIndex(0));
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kGardenName) == 0,
		      "weak floor room is dropped before a boss level");
	}

	// A selected class with no factory is not silently replaced.
	check(!special::SpecialRoom::hasRoomFactory("com.testrooms.NoFactory"),
	      "unregistered class has no factory");
	check(!special::SpecialRoom::registerRoomFactory(kGardenName,
	                                                 []() -> special::SpecialRoom* {
		                                                 return new FakeGardenRoom();
	                                                 }),
	      "duplicate factory keeps the first registration");
}

void testSpecialBundle() {
	const int64_t seed = 0xABCD;
	{
		Seeded s(seed);
		special::SpecialRoom::initForRun();
	}
	spd::Bundle bundle;
	special::SpecialRoom::storeRoomsInBundle(bundle);

	std::vector<const char*> saved;
	for (const spd::Class* c : special::SpecialRoom::runSpecials) {
		saved.push_back(c->name);
	}

	{
		Seeded s(seed + 1);
		special::SpecialRoom::initForRun();
	}
	special::SpecialRoom::restoreRoomsFromBundle(bundle);
	check(sameNames(special::SpecialRoom::runSpecials, saved),
	      "runSpecials bundle round-trip");

	// The pit depth is saved too.
	spdn::Dungeon::depth = 3;
	special::SpecialRoom::initForRun();
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kWeakFloorName));
	special::SpecialRoom::runSpecials.clear();
	special::SpecialRoom::runSpecials.add(cls(kWeakFloorName));
	{
		Seeded s(21);
		special::SpecialRoom::createRoom();  // arms pit at depth 4
	}
	spd::Bundle pitBundle;
	special::SpecialRoom::storeRoomsInBundle(pitBundle);
	special::SpecialRoom::resetPitRoom(4);

	spdn::Dungeon::depth = 4;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(22);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kGardenName) == 0,
		      "pit disarmed before restore");
	}

	special::SpecialRoom::restoreRoomsFromBundle(pitBundle);
	spdn::Dungeon::depth = 4;
	special::SpecialRoom::floorSpecials.clear();
	special::SpecialRoom::floorSpecials.add(cls(kGardenName));
	{
		Seeded s(23);
		const spd::Ref<special::SpecialRoom> r =
			special::SpecialRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kPitName) == 0,
		      "pit depth round-trips");
	}

	// Missing key: Java re-initialises the run and reports the problem.
	special::SpecialRoom::runSpecials.clear();
	spd::Bundle empty;
	special::SpecialRoom::restoreRoomsFromBundle(empty);
	checkEq(special::SpecialRoom::runSpecials.size(), 19,
	        "missing specials key re-initialises the run");
}

void testSecretInitForRun() {
	const int64_t seed = 0x5EED;
	{
		Seeded s(seed);
		secret::SecretRoom::initForRun();
	}
	std::vector<const char*> actual;
	for (const spd::Class* c : secret::SecretRoom::runSecrets) {
		actual.push_back(c->name);
	}
	checkEq(static_cast<long long>(actual.size()), 12,
	        "runSecrets has 12 entries");
	for (size_t i = 0; i < actual.size(); i++) {
		for (size_t j = i + 1; j < actual.size(); j++) {
			check(std::strcmp(actual[i], actual[j]) != 0,
			      "runSecrets entries are unique");
		}
	}

	// Manual replay: five Float draws for the region budgets, then Java's
	// Collections.shuffle.
	Seeded s(seed);
	for (int i = 0; i < 5; i++) (void)Random::Float();
	std::vector<const spd::Class*> expected;
	for (const char* n : kSecretNames) expected.push_back(cls(n));
	Random::shuffle(expected);
	std::vector<const char*> expectedNames;
	for (const spd::Class* c : expected) expectedNames.push_back(c->name);
	check(sameNameVectors(actual, expectedNames),
	      "initForRun replays Java's shuffle");
}

void testSecretsForFloor() {
	// Depth 1 returns before any draw.
	int probeA = 0;
	{
		Seeded s(77);
		checkEq(secret::SecretRoom::secretsForFloor(1), 0,
		        "depth 1 has no secret room");
		probeA = Random::Int(1000);
	}
	int probeB = 0;
	{
		Seeded s(77);
		probeB = Random::Int(1000);
	}
	checkEq(probeA, probeB, "depth 1 consumes no random draw");

	{
		Seeded s(0xBEEF);
		secret::SecretRoom::initForRun();
	}
	int totals[5] = {0, 0, 0, 0, 0};
	for (int depth = 2; depth <= 24; depth++) {
		if (depth % 5 == 0) continue;  // boss floors have no RegularLevel
		const int n = secret::SecretRoom::secretsForFloor(depth);
		check(n >= 0 && n <= 4, "secrets per floor is sane");
		totals[(depth - 1) / 5] += n;
		if (depth % 5 == 4) {
			checkEq(secret::SecretRoom::secretsForFloor(depth), 0,
			        "region budget is consumed by its last floor");
		}
	}
	for (int region = 0; region < 4; region++) {
		check(totals[region] >= 2 && totals[region] <= 3,
		      "each region gets 2 or 3 secret rooms");
	}
	checkEq(totals[4], 3, "region 5 has exactly 3 secret rooms");
}

void testSecretCreateRoom() {
	secret::SecretRoom::runSecrets.clear();
	secret::SecretRoom::runSecrets.add(cls(kSecretGardenName));
	secret::SecretRoom::runSecrets.add(cls(kSecretWellName));
	secret::SecretRoom::runSecrets.add(cls(kSecretHoardName));

	{
		Seeded s(seedForChanceIndex(1));
		const spd::Ref<secret::SecretRoom> r =
			secret::SecretRoom::createRoom();
		check(std::strcmp(r->javaClassName(), kSecretWellName) == 0,
		      "createRoom returns the selected secret");
		check(r->isInstanceOf(secret::SecretRoom::JAVA_CLASS_NAME),
		      "created secret is a SecretRoom");
	}
	checkEq(secret::SecretRoom::runSecrets.size(), 3,
	        "secret queue keeps its size");
	check(std::strcmp(secret::SecretRoom::runSecrets.get(2)->name,
	                  kSecretWellName) == 0,
	      "selected secret moves to the end of the queue");
}

void testSecretBundle() {
	const int64_t seed = 0x2468;
	{
		Seeded s(seed);
		secret::SecretRoom::initForRun();
		secret::SecretRoom::secretsForFloor(2);
		secret::SecretRoom::secretsForFloor(3);
	}
	spd::Bundle bundle;
	secret::SecretRoom::storeRoomsInBundle(bundle);

	std::vector<const char*> saved;
	for (const spd::Class* c : secret::SecretRoom::runSecrets) {
		saved.push_back(c->name);
	}

	{
		Seeded s(seed);
		secret::SecretRoom::initForRun();
		secret::SecretRoom::secretsForFloor(2);
		secret::SecretRoom::secretsForFloor(3);
	}

	// The per-floor split draws from the generator, but a region's five floors
	// always spend exactly its budget (each floor takes floor(budget/floorsLeft)
	// or that plus one, and the last floor takes the remainder), so the sum is
	// deterministic.
	int controlRegion = 0;
	for (int depth = 5; depth <= 9; depth++) {
		controlRegion += secret::SecretRoom::secretsForFloor(depth);
	}

	// Replay with another seed and spend region 1, so the in-memory counters no
	// longer match the saved ones: only a real restore brings the budget back.
	{
		Seeded s(seed + 1);
		secret::SecretRoom::initForRun();
	}
	for (int depth = 5; depth <= 9; depth++) {
		(void)secret::SecretRoom::secretsForFloor(depth);
	}

	secret::SecretRoom::runSecrets.clear();
	secret::SecretRoom::restoreRoomsFromBundle(bundle);
	check(sameNames(secret::SecretRoom::runSecrets, saved),
	      "runSecrets bundle round-trip");
	int restoredRegion = 0;
	for (int depth = 5; depth <= 9; depth++) {
		restoredRegion += secret::SecretRoom::secretsForFloor(depth);
	}
	checkEq(restoredRegion, controlRegion,
	        "region counters bundle round-trip");

	// Missing key: Java re-initialises the run and reports the problem.
	secret::SecretRoom::runSecrets.clear();
	spd::Bundle empty;
	secret::SecretRoom::restoreRoomsFromBundle(empty);
	checkEq(secret::SecretRoom::runSecrets.size(), 12,
	        "missing secrets key re-initialises the run");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see (same anchor as
	// tests/bundle).
	(void)spd::registeredClassCount();

	const int32_t oldDepth = spdn::Dungeon::depth;
	const int oldLab = spdn::Dungeon::LimitedDrops::LAB_ROOM.count;

	testGeometryAndInstanceOf();
	testEntrance();
	testEntranceBundle();
	testSpecialInitForRun();
	testSpecialInitForFloor();

	registerAllFakes();
	testSpecialCreateRoom();
	testSpecialBundle();

	testSecretInitForRun();
	testSecretsForFloor();
	testSecretCreateRoom();
	testSecretBundle();

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = oldLab;

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
