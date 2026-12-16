// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultTreasureRoom (SPN v4.0.3). See VaultTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultBookcaseTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultCircleScanTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamePathRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamesTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultHardLaserTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultLaserTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultManyScansRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultMultipleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultSingleEnemyTreasureRoom.h"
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
namespace treasure {

using spd::game::com::watabou::utils::Random;

namespace {

constexpr const char* kEntrance = "entrance";

// Java: private static final ArrayList<Class<? extends VaultTreasureRoom>>
// T1_ROOMS/T2_ROOMS/T3_ROOMS (:82-92). Kept as the dotted JVM names, exactly
// the registry keys.
const std::vector<const char*>& t1Rooms() {
	static const std::vector<const char*> value = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamePathRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultLaserTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultCircleScanTreasureRoom",
	};
	return value;
}

const std::vector<const char*>& t2Rooms() {
	static const std::vector<const char*> value = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultSingleEnemyTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultBookcaseTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamesTreasureRoom",
	};
	return value;
}

const std::vector<const char*>& t3Rooms() {
	static const std::vector<const char*> value = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultManyScansRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultMultipleEnemyTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultHardLaserTreasureRoom",
	};
	return value;
}

// Java: public static ArrayList<Class<? extends VaultTreasureRoom>>
// treasuresToSpawn (:94). Function-local so every translation unit shares one
// instance, like the Java static.
std::vector<const char*>& treasuresToSpawn() {
	static std::vector<const char*> value;
	return value;
}

}  // namespace

// Java: @Override public int maxConnections(int direction) { return 1; }
int VaultTreasureRoom::maxConnections(int direction) const {
	(void)direction;
	return 1;
}

// Java: public Door entrance() (:41-52). The cache is Java's nullable field;
// a null Ref is null.
spd::Ref<VaultTreasureRoom::Door> VaultTreasureRoom::entrance() {
	if (entrance_ == nullptr) {
		if (connected.isEmpty()) {
			return nullptr;
		}
		// Java: connected.values().iterator().next() -- first insertion order.
		entrance_ = connected.entries().front().value;
	}
	return entrance_;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:54-62)
void VaultTreasureRoom::storeInBundle(spd::Bundle& bundle) const {
	VaultRoom::storeInBundle(bundle);
	// Java's storeInBundle calls the non-const entrance() (it lazily fills the
	// cache). The C++ save callback is const, so the cache fill is made
	// explicit here -- same lazy behaviour, same persisted door.
	spd::Ref<Door> entranceDoor = const_cast<VaultTreasureRoom*>(this)->entrance();
	if (entranceDoor != nullptr) {
		bundle.putBundlable(kEntrance, entranceDoor.get());
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:64-70)
void VaultTreasureRoom::restoreFromBundle(spd::Bundle& bundle) {
	VaultRoom::restoreFromBundle(bundle);
	if (bundle.contains(kEntrance)) {
		entrance_ = spd::Ref<Door>(static_cast<Door*>(bundle.get(kEntrance)));
	}
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) { return false; }
bool VaultTreasureRoom::canPlaceItem(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
bool VaultTreasureRoom::canPlaceCharacter(
	const spd::game::com::watabou::utils::Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

// Static-archive linkage: nextRoom() creates these rooms only through the
// registry (spd::newInstance of the dotted name), so a static library would
// drop their translation units and SPD_REGISTER_CLASS initialisers. These
// never-invoked thunks supply the missing references; the volatile reads in
// generateRoomList() stop the optimiser discarding them (Level.cpp
// kLinkPiranha pattern).
spd::Ref<VaultBookcaseTreasureRoom> (*volatile const kLinkVaultBookcaseTreasureRoom)() =
	[]() { return spd::makeRef<VaultBookcaseTreasureRoom>(); };
spd::Ref<VaultCircleScanTreasureRoom> (*volatile const kLinkVaultCircleScanTreasureRoom)() =
	[]() { return spd::makeRef<VaultCircleScanTreasureRoom>(); };
spd::Ref<VaultFlamePathRoom> (*volatile const kLinkVaultFlamePathRoom)() =
	[]() { return spd::makeRef<VaultFlamePathRoom>(); };
spd::Ref<VaultFlamesTreasureRoom> (*volatile const kLinkVaultFlamesTreasureRoom)() =
	[]() { return spd::makeRef<VaultFlamesTreasureRoom>(); };
spd::Ref<VaultHardLaserTreasureRoom> (*volatile const kLinkVaultHardLaserTreasureRoom)() =
	[]() { return spd::makeRef<VaultHardLaserTreasureRoom>(); };
spd::Ref<VaultLaserTreasureRoom> (*volatile const kLinkVaultLaserTreasureRoom)() =
	[]() { return spd::makeRef<VaultLaserTreasureRoom>(); };
spd::Ref<VaultManyScansRoom> (*volatile const kLinkVaultManyScansRoom)() =
	[]() { return spd::makeRef<VaultManyScansRoom>(); };
spd::Ref<VaultMultipleEnemyTreasureRoom> (*volatile const kLinkVaultMultipleEnemyTreasureRoom)() =
	[]() { return spd::makeRef<VaultMultipleEnemyTreasureRoom>(); };
spd::Ref<VaultSingleEnemyTreasureRoom> (*volatile const kLinkVaultSingleEnemyTreasureRoom)() =
	[]() { return spd::makeRef<VaultSingleEnemyTreasureRoom>(); };

// Java: public static void generateRoomList() (:97-119). The three
// Collections.shuffle draws are kept in Java's exact order (T1, T2, T3), then
// the round-robin takes one class from each tier per pass.
void VaultTreasureRoom::generateRoomList() {
	// Keep the hand-registered treasure room TUs linked (see the thunks above).
	(void)kLinkVaultBookcaseTreasureRoom;
	(void)kLinkVaultCircleScanTreasureRoom;
	(void)kLinkVaultFlamePathRoom;
	(void)kLinkVaultFlamesTreasureRoom;
	(void)kLinkVaultHardLaserTreasureRoom;
	(void)kLinkVaultLaserTreasureRoom;
	(void)kLinkVaultManyScansRoom;
	(void)kLinkVaultMultipleEnemyTreasureRoom;
	(void)kLinkVaultSingleEnemyTreasureRoom;

	std::vector<const char*> t1s = t1Rooms();
	Random::shuffle(t1s);
	std::vector<const char*> t2s = t2Rooms();
	Random::shuffle(t2s);
	std::vector<const char*> t3s = t3Rooms();
	Random::shuffle(t3s);

	std::vector<std::vector<const char*>> fullList;
	// always generate in order of T1, T2, T3
	fullList.push_back(t1s);
	fullList.push_back(t2s);
	fullList.push_back(t3s);

	treasuresToSpawn().clear();
	while (!fullList.empty()) {
		std::vector<const char*> current = fullList.front();
		fullList.erase(fullList.begin());
		treasuresToSpawn().push_back(current.front());
		current.erase(current.begin());
		if (!current.empty()) {
			fullList.push_back(current);
		}
	}
}

// Java: public static VaultTreasureRoom nextRoom() (:121-123)
VaultTreasureRoom* VaultTreasureRoom::nextRoom() {
	if (treasuresToSpawn().empty()) {
		// Java: ArrayList.remove(0) on an empty list.
		spd::throwJavaException(
			"IndexOutOfBoundsException",
			"VaultTreasureRoom::nextRoom(): treasuresToSpawn is empty "
			"(generateRoomList() was not run)");
	}
	const char* const javaName = treasuresToSpawn().front();
	treasuresToSpawn().erase(treasuresToSpawn().begin());

	spd::Bundlable* const created = spd::newInstance(javaName);
	if (created == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultTreasureRoom::nextRoom(): class %s is not registered",
			javaName);
	}
	VaultTreasureRoom* const room = static_cast<VaultTreasureRoom*>(created);
	if (std::strcmp(room->javaClassName(), javaName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"VaultTreasureRoom::nextRoom(): entry %s built %s", javaName,
			room->javaClassName());
	}
	return room;
}

const char* VaultTreasureRoom::javaClassName() const { return JAVA_CLASS_NAME; }

}  // namespace treasure
}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
