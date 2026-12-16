// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRoom
// (SPN v4.0.3). See SecretRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretArtilleryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretChestChasmRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretGardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoneypotRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLaboratoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLarderRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretMazeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRunestoneRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretSummoningRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretWellRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

using spd::game::com::watabou::utils::Random;

namespace {

// Java: ALL_SECRETS (:37-41), declaration order.
constexpr const char* kAllSecrets[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretGardenRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLaboratoryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLibraryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLarderRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretWellRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretRunestoneRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretArtilleryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretChestChasmRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoneypotRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoardRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretMazeRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretSummoningRoom",
};

// Java: baseRegionSecrets (:47)
constexpr float kBaseRegionSecrets[5] = {2.0f, 2.25f, 2.5f, 2.75f, 3.0f};

constexpr const char* ROOMS = "secret_rooms";
constexpr const char* REGIONS = "region_secrets";

// See the kLink* reads in roomClass().
spd::Ref<SecretArtilleryRoom> (*volatile const kLinkSecretArtilleryRoom)() =
	[]() { return spd::makeRef<SecretArtilleryRoom>(); };
spd::Ref<SecretChestChasmRoom> (*volatile const kLinkSecretChestChasmRoom)() =
	[]() { return spd::makeRef<SecretChestChasmRoom>(); };
spd::Ref<SecretGardenRoom> (*volatile const kLinkSecretGardenRoom)() = []() {
	return spd::makeRef<SecretGardenRoom>();
};
spd::Ref<SecretHoardRoom> (*volatile const kLinkSecretHoardRoom)() = []() {
	return spd::makeRef<SecretHoardRoom>();
};
spd::Ref<SecretHoneypotRoom> (*volatile const kLinkSecretHoneypotRoom)() = []() {
	return spd::makeRef<SecretHoneypotRoom>();
};
spd::Ref<SecretLaboratoryRoom> (*volatile const kLinkSecretLaboratoryRoom)() =
	[]() { return spd::makeRef<SecretLaboratoryRoom>(); };
spd::Ref<SecretLarderRoom> (*volatile const kLinkSecretLarderRoom)() = []() {
	return spd::makeRef<SecretLarderRoom>();
};
spd::Ref<SecretLibraryRoom> (*volatile const kLinkSecretLibraryRoom)() = []() {
	return spd::makeRef<SecretLibraryRoom>();
};
spd::Ref<SecretMazeRoom> (*volatile const kLinkSecretMazeRoom)() = []() {
	return spd::makeRef<SecretMazeRoom>();
};
spd::Ref<SecretRunestoneRoom> (*volatile const kLinkSecretRunestoneRoom)() =
	[]() { return spd::makeRef<SecretRunestoneRoom>(); };
spd::Ref<SecretSummoningRoom> (*volatile const kLinkSecretSummoningRoom)() =
	[]() { return spd::makeRef<SecretSummoningRoom>(); };
spd::Ref<SecretWellRoom> (*volatile const kLinkSecretWellRoom)() = []() {
	return spd::makeRef<SecretWellRoom>();
};

const spd::Class* roomClass(const char* javaName) {
	// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern): the
	// concrete secret rooms are named here only as strings, so a static
	// library drops their TUs (and SPD_REGISTER_CLASS initializers) unless
	// some linked TU references a symbol from them. See kLinkSecretGardenRoom.
	(void)kLinkSecretArtilleryRoom;
	(void)kLinkSecretChestChasmRoom;
	(void)kLinkSecretGardenRoom;
	(void)kLinkSecretHoardRoom;
	(void)kLinkSecretHoneypotRoom;
	(void)kLinkSecretLaboratoryRoom;
	(void)kLinkSecretLarderRoom;
	(void)kLinkSecretLibraryRoom;
	(void)kLinkSecretMazeRoom;
	(void)kLinkSecretRunestoneRoom;
	(void)kLinkSecretSummoningRoom;
	(void)kLinkSecretWellRoom;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SecretRoom: class %s is not in the save registry", javaName);
	}
	return cls;
}

// createRoom() instantiates through SpecialRoom's factory table
// (Reflection.newInstance in Java). Every concrete secret room is ported, so
// register them all; the lambdas return special::SpecialRoom* because the
// table's function type has no covariant returns.
const bool kSecretFactoriesRegistered = []() {
	struct Entry {
		const char* name;
		special::SpecialRoom* (*factory)();
	};
	static const Entry kEntries[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretArtilleryRoom",
		 []() -> special::SpecialRoom* { return new SecretArtilleryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretChestChasmRoom",
		 []() -> special::SpecialRoom* { return new SecretChestChasmRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretGardenRoom",
		 []() -> special::SpecialRoom* { return new SecretGardenRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretHoardRoom",
		 []() -> special::SpecialRoom* { return new SecretHoardRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretHoneypotRoom",
		 []() -> special::SpecialRoom* { return new SecretHoneypotRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretLaboratoryRoom",
		 []() -> special::SpecialRoom* { return new SecretLaboratoryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretLarderRoom",
		 []() -> special::SpecialRoom* { return new SecretLarderRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretLibraryRoom",
		 []() -> special::SpecialRoom* { return new SecretLibraryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretMazeRoom",
		 []() -> special::SpecialRoom* { return new SecretMazeRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRunestoneRoom",
		 []() -> special::SpecialRoom* { return new SecretRunestoneRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretSummoningRoom",
		 []() -> special::SpecialRoom* { return new SecretSummoningRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretWellRoom",
		 []() -> special::SpecialRoom* { return new SecretWellRoom(); }},
	};
	for (const Entry& e : kEntries) {
		special::SpecialRoom::registerRoomFactory(e.name, e.factory);
	}
	return true;
}();

}  // namespace

// Java: public static ArrayList<Class<? extends SecretRoom>> runSecrets
spd::ArrayList<const spd::Class*> SecretRoom::runSecrets;

// Java: private static int[] regionSecretsThisRun = new int[5];
int SecretRoom::regionSecretsThisRun_[5] = {0, 0, 0, 0, 0};

// Java: public static void initForRun() (:50-64)
void SecretRoom::initForRun() {
	float regionChances[5];
	for (int i = 0; i < 5; i++) regionChances[i] = kBaseRegionSecrets[i];

	for (int i = 0; i < 5; i++) {
		regionSecretsThisRun_[i] = spd::Math::toInt(regionChances[i]);
		// Java: regionChances[i] % 1f -- the fractional part, one draw each.
		if (Random::Float() < std::fmod(regionChances[i], 1.0f)) {
			regionSecretsThisRun_[i]++;
		}
	}

	runSecrets.clear();
	for (const char* name : kAllSecrets) {
		runSecrets.add(roomClass(name));
	}
	// Java: Random.shuffle(runSecrets) -> Collections.shuffle(List, Random)
	Random::shuffle(runSecrets.vec());
}

// Java: public static int secretsForFloor(int depth) (:66-88)
int SecretRoom::secretsForFloor(int depth) {
	if (depth == 1) return 0;

	const int region = depth / 5;
	const int floor = depth % 5;

	if (region < 0 || region >= 5) {
		// Java indexes regionSecretsThisRun[region] unchecked.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"SecretRoom::secretsForFloor: region %d for depth %d", region,
			depth);
	}

	const int floorsLeft = 5 - floor;

	float secrets;
	if (floorsLeft == 0) {
		secrets = static_cast<float>(regionSecretsThisRun_[region]);
	} else {
		secrets = regionSecretsThisRun_[region] /
		          static_cast<float>(floorsLeft);
		if (Random::Float() < std::fmod(secrets, 1.0f)) {
			secrets = spd::Math::ceil(secrets);
		} else {
			secrets = spd::Math::floor(secrets);
		}
	}

	regionSecretsThisRun_[region] -= spd::Math::toInt(secrets);
	return spd::Math::toInt(secrets);
}

// Java: public static SecretRoom createRoom() (:90-101)
spd::Ref<SecretRoom> SecretRoom::createRoom() {
	// 60% chance for front of queue, 30% for next, 10% for one after
	const float weights[] = {6, 3, 1};
	int index = Random::chances(weights, 3);
	while (index >= runSecrets.size()) index--;
	if (index < 0) {
		// Java: runSecrets.get(-1) -> ArrayIndexOutOfBoundsException.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"SecretRoom::createRoom: empty runSecrets");
	}

	spd::Ref<SpecialRoom> r = instantiateRoom(runSecrets.get(index));
	if (!r->isInstanceOf(JAVA_CLASS_NAME)) {
		spd::throwJavaException(
			"ClassCastException",
			"SecretRoom::createRoom: %s is not a SecretRoom",
			r->javaClassName());
	}

	// Java moves the chosen class to the end of the queue.
	runSecrets.add(runSecrets.remove(index));

	return std::static_pointer_cast<SecretRoom>(r);
}

// Java: public static void restoreRoomsFromBundle(Bundle bundle) (:106-117)
void SecretRoom::restoreRoomsFromBundle(spd::Bundle& bundle) {
	runSecrets.clear();
	if (bundle.contains(ROOMS)) {
		for (spd::Class* type : bundle.getClassArray(ROOMS)) {
			if (type != nullptr) runSecrets.add(type);
		}
		const std::vector<int> regions = bundle.getIntArray(REGIONS);
		if (regions.size() < 5) {
			// Java assigns the array as-is; a short array crashes later.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"SecretRoom::restoreRoomsFromBundle: region_secrets has %d "
				"entries, expected 5",
				static_cast<int>(regions.size()));
		}
		for (int i = 0; i < 5; i++) regionSecretsThisRun_[i] = regions[i];
	} else {
		initForRun();
		// Java: ShatteredPixelDungeon.reportException(new Exception(...))
		spd::javaLog("SecretRoom: secrets array didn't exist!");
	}
}

// Java: public static void storeRoomsInBundle(Bundle bundle) (:119-122)
void SecretRoom::storeRoomsInBundle(spd::Bundle& bundle) {
	const std::vector<const spd::Class*> classes = runSecrets.toArray();
	bundle.putClassArray(ROOMS, classes.empty() ? nullptr : classes.data(),
	                     classes.size());
	bundle.putIntArray(REGIONS, regionSecretsThisRun_, 5);
}

bool SecretRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
