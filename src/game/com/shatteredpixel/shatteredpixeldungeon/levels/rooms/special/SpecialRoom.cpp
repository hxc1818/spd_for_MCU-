// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SpecialRoom
// (SPN v4.0.3). See SpecialRoom.h for the representation decisions and the
// unported-concrete-room policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ArmoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CryptRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalChoiceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalPathRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalVaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/GardenRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LaboratoryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/LibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicWellRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/PoolRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/RunestoneRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SacrificeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SentryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StatueRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/StorageRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ToxicGasRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TrapsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TreasuryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/WeakFloorRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Random;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}

constexpr const char* kEquipSpecials[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CryptRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"PoolRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ArmoryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SentryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"StatueRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalVaultRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalChoiceRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SacrificeRoom",
};

constexpr const char* kConsumableSpecials[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"RunestoneRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"GardenRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"LibraryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"StorageRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"TreasuryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicWellRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"TrapsRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalPathRoom",
};

constexpr const char* kCrystalKeySpecials[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"PitRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalVaultRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalChoiceRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalPathRoom",
};

constexpr const char* kPotionSpawnRooms[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"PoolRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SentryRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"StorageRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"TrapsRoom",
};

constexpr const char* kPitRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom";
constexpr const char* kLaboratoryRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"LaboratoryRoom";
constexpr const char* kWeakFloorRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom";

constexpr const char* kDoorClassName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room$Door";

// See the kLink* reads in roomClass().
spd::Ref<ArmoryRoom> (*volatile const kLinkArmoryRoom)() = []() {
	return spd::makeRef<ArmoryRoom>();
};
spd::Ref<CryptRoom> (*volatile const kLinkCryptRoom)() = []() {
	return spd::makeRef<CryptRoom>();
};
spd::Ref<CrystalChoiceRoom> (*volatile const kLinkCrystalChoiceRoom)() = []() {
	return spd::makeRef<CrystalChoiceRoom>();
};
spd::Ref<CrystalPathRoom> (*volatile const kLinkCrystalPathRoom)() = []() {
	return spd::makeRef<CrystalPathRoom>();
};
spd::Ref<CrystalVaultRoom> (*volatile const kLinkCrystalVaultRoom)() = []() {
	return spd::makeRef<CrystalVaultRoom>();
};
spd::Ref<GardenRoom> (*volatile const kLinkGardenRoom)() = []() {
	return spd::makeRef<GardenRoom>();
};
spd::Ref<LaboratoryRoom> (*volatile const kLinkLaboratoryRoom)() = []() {
	return spd::makeRef<LaboratoryRoom>();
};
spd::Ref<LibraryRoom> (*volatile const kLinkLibraryRoom)() = []() {
	return spd::makeRef<LibraryRoom>();
};
spd::Ref<MagicalFireRoom> (*volatile const kLinkMagicalFireRoom)() = []() {
	return spd::makeRef<MagicalFireRoom>();
};
spd::Ref<MagicWellRoom> (*volatile const kLinkMagicWellRoom)() = []() {
	return spd::makeRef<MagicWellRoom>();
};
spd::Ref<PitRoom> (*volatile const kLinkPitRoom)() = []() {
	return spd::makeRef<PitRoom>();
};
spd::Ref<PoolRoom> (*volatile const kLinkPoolRoom)() = []() {
	return spd::makeRef<PoolRoom>();
};
spd::Ref<RunestoneRoom> (*volatile const kLinkRunestoneRoom)() = []() {
	return spd::makeRef<RunestoneRoom>();
};
spd::Ref<SacrificeRoom> (*volatile const kLinkSacrificeRoom)() = []() {
	return spd::makeRef<SacrificeRoom>();
};
spd::Ref<SentryRoom> (*volatile const kLinkSentryRoom)() = []() {
	return spd::makeRef<SentryRoom>();
};
spd::Ref<StatueRoom> (*volatile const kLinkStatueRoom)() = []() {
	return spd::makeRef<StatueRoom>();
};
spd::Ref<StorageRoom> (*volatile const kLinkStorageRoom)() = []() {
	return spd::makeRef<StorageRoom>();
};
spd::Ref<ToxicGasRoom> (*volatile const kLinkToxicGasRoom)() = []() {
	return spd::makeRef<ToxicGasRoom>();
};
spd::Ref<TrapsRoom> (*volatile const kLinkTrapsRoom)() = []() {
	return spd::makeRef<TrapsRoom>();
};
spd::Ref<TreasuryRoom> (*volatile const kLinkTreasuryRoom)() = []() {
	return spd::makeRef<TreasuryRoom>();
};
spd::Ref<WeakFloorRoom> (*volatile const kLinkWeakFloorRoom)() = []() {
	return spd::makeRef<WeakFloorRoom>();
};

// Java's bundle keys (:64, :192-193).
constexpr const char* ENTRANCE = "entrance";
constexpr const char* ROOMS = "special_rooms";
constexpr const char* PIT = "pit_needed";

// Java: Class literals always resolve; a missing registry entry is a port
// wiring bug, not game data, so it is loud (Java would NPE on the class).
const spd::Class* roomClass(const char* javaName) {
	// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern):
	// every concrete special room is named here only as a string, so a static
	// library drops its TU (and SPD_REGISTER_CLASS initializer) unless some
	// linked TU references a symbol from it. These never-called thunks supply
	// the constructor references; the volatile reads keep them alive.
	(void)kLinkArmoryRoom;
	(void)kLinkCryptRoom;
	(void)kLinkCrystalChoiceRoom;
	(void)kLinkCrystalPathRoom;
	(void)kLinkCrystalVaultRoom;
	(void)kLinkGardenRoom;
	(void)kLinkLaboratoryRoom;
	(void)kLinkLibraryRoom;
	(void)kLinkMagicalFireRoom;
	(void)kLinkMagicWellRoom;
	(void)kLinkPitRoom;
	(void)kLinkPoolRoom;
	(void)kLinkRunestoneRoom;
	(void)kLinkSacrificeRoom;
	(void)kLinkSentryRoom;
	(void)kLinkStatueRoom;
	(void)kLinkStorageRoom;
	(void)kLinkToxicGasRoom;
	(void)kLinkTrapsRoom;
	(void)kLinkTreasuryRoom;
	(void)kLinkWeakFloorRoom;

	const spd::Class* cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpecialRoom: class %s is not in the save registry", javaName);
	}
	return cls;
}

template <size_t N>
spd::ArrayList<const spd::Class*> classList(const char* const (&names)[N]) {
	spd::ArrayList<const spd::Class*> list;
	for (size_t i = 0; i < N; i++) list.add(roomClass(names[i]));
	return list;
}

spd::ArrayList<const spd::Class*> equipSpecials() {
	return classList(kEquipSpecials);
}

spd::ArrayList<const spd::Class*> consumableSpecials() {
	return classList(kConsumableSpecials);
}

spd::ArrayList<const spd::Class*> potionSpawnRooms() {
	return classList(kPotionSpawnRooms);
}

// ------------------------------------------------------ C++ factory table
using Factory = SpecialRoom* (*)();

std::unordered_map<std::string, Factory>& roomFactories() {
	static std::unordered_map<std::string, Factory> table;
	return table;
}

// Java instantiates each pool entry with Reflection.newInstance(type). Every
// concrete special room is ported, so the factory table is complete here; the
// entries are direct constructor references (the same reason the kLink*
// anchors exist: a registry lookup is not a symbol reference).
const bool kFactoriesRegistered = []() {
	struct Entry {
		const char* name;
		Factory factory;
	};
	static const Entry kEntries[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ArmoryRoom",
		 []() -> SpecialRoom* { return new ArmoryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CryptRoom",
		 []() -> SpecialRoom* { return new CryptRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalChoiceRoom",
		 []() -> SpecialRoom* { return new CrystalChoiceRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalPathRoom",
		 []() -> SpecialRoom* { return new CrystalPathRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalVaultRoom",
		 []() -> SpecialRoom* { return new CrystalVaultRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.GardenRoom",
		 []() -> SpecialRoom* { return new GardenRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LaboratoryRoom",
		 []() -> SpecialRoom* { return new LaboratoryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.LibraryRoom",
		 []() -> SpecialRoom* { return new LibraryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicalFireRoom",
		 []() -> SpecialRoom* { return new MagicalFireRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicWellRoom",
		 []() -> SpecialRoom* { return new MagicWellRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom",
		 []() -> SpecialRoom* { return new PitRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom",
		 []() -> SpecialRoom* { return new PoolRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.RunestoneRoom",
		 []() -> SpecialRoom* { return new RunestoneRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SacrificeRoom",
		 []() -> SpecialRoom* { return new SacrificeRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom",
		 []() -> SpecialRoom* { return new SentryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom",
		 []() -> SpecialRoom* { return new StatueRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StorageRoom",
		 []() -> SpecialRoom* { return new StorageRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ToxicGasRoom",
		 []() -> SpecialRoom* { return new ToxicGasRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom",
		 []() -> SpecialRoom* { return new TrapsRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TreasuryRoom",
		 []() -> SpecialRoom* { return new TreasuryRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.WeakFloorRoom",
		 []() -> SpecialRoom* { return new WeakFloorRoom(); }},
	};
	for (const Entry& e : kEntries) {
		roomFactories().emplace(e.name, e.factory);
	}
	return true;
}();

}  // namespace

// Java: private static ArrayList<Class<? extends Room>> runSpecials / floorSpecials
spd::ArrayList<const spd::Class*> SpecialRoom::runSpecials;
spd::ArrayList<const spd::Class*> SpecialRoom::floorSpecials;

// Java: private static int pitNeededDepth = -1;
int SpecialRoom::pitNeededDepth_ = -1;

// Java: public static final ArrayList<Class<? extends SpecialRoom>>
// CRYSTAL_KEY_SPECIALS
spd::ArrayList<const spd::Class*> SpecialRoom::crystalKeySpecials() {
	return classList(kCrystalKeySpecials);
}

// ---------------------------------------------------------------------------
// Geometry and connections (:37-49)
// ---------------------------------------------------------------------------

int SpecialRoom::minWidth() const { return 5; }
int SpecialRoom::maxWidth() const { return 10; }
int SpecialRoom::minHeight() const { return 5; }
int SpecialRoom::maxHeight() const { return 10; }

// Java: @Override public int maxConnections(int direction) { return 1; }
int SpecialRoom::maxConnections(int direction) const {
	(void)direction;
	return 1;
}

// ---------------------------------------------------------------------------
// Entrance (:51-80)
// ---------------------------------------------------------------------------

// Java: public Door entrance() (:53-62). The cache is Java's `entrance` field;
// a null Door in the first connection keeps the field null, so Java retries on
// the next call -- reproduced here.
spd::Ref<SpecialRoom::Door> SpecialRoom::entrance() const {
	if (entrance_ == nullptr) {
		if (connected.isEmpty()) {
			return nullptr;
		}
		entrance_ = connected.entries().front().value;
	}
	return entrance_;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:67-72)
void SpecialRoom::storeInBundle(spd::Bundle& bundle) const {
	Room::storeInBundle(bundle);
	const spd::Ref<Door> e = entrance();
	if (e != nullptr) {
		bundle.putBundlable(ENTRANCE, e.get());
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:75-80)
void SpecialRoom::restoreFromBundle(spd::Bundle& bundle) {
	Room::restoreFromBundle(bundle);
	if (bundle.contains(ENTRANCE)) {
		spd::Bundlable* restored = bundle.get(ENTRANCE);
		if (restored == nullptr) {
			entrance_.reset();  // Java: entrance = (Door) null
			return;
		}
		if (std::strcmp(restored->javaClassName(), kDoorClassName) != 0) {
			spd::throwJavaException(
				"ClassCastException",
				"SpecialRoom: entrance is %s, not a Room$Door",
				restored->javaClassName());
		}
		entrance_ = spd::Ref<Door>(static_cast<Door*>(restored));
	}
}

// ---------------------------------------------------------------------------
// Run/floor pools (:109-211)
// ---------------------------------------------------------------------------

// Java: public static void initForRun() (:111-129)
void SpecialRoom::initForRun() {
	runSpecials.clear();

	spd::ArrayList<const spd::Class*> runEquipSpecials = equipSpecials();
	spd::ArrayList<const spd::Class*> runConsSpecials = consumableSpecials();

	// Java: Random.shuffle(list) -> Collections.shuffle(list, generators.peek())
	Random::shuffle(runEquipSpecials.vec());
	Random::shuffle(runConsSpecials.vec());

	// TODO (Java's): always a consumable special first, as there is one more
	// of them; adjust if the tables change.
	runSpecials.add(runConsSpecials.remove(0));

	while (!runEquipSpecials.isEmpty() || !runConsSpecials.isEmpty()) {
		if (!runEquipSpecials.isEmpty()) {
			runSpecials.add(runEquipSpecials.remove(0));
		}
		if (!runConsSpecials.isEmpty()) {
			runSpecials.add(runConsSpecials.remove(0));
		}
	}

	pitNeededDepth_ = -1;
}

// Java: public static void initForFloor() (:131-139)
void SpecialRoom::initForFloor() {
	floorSpecials = runSpecials;

	// laboratory rooms spawn on floor 3 or 4 each chapter
	if (Dungeon::labRoomNeeded()) {
		Dungeon::LimitedDrops::LAB_ROOM.count++;
		floorSpecials.add(0, roomClass(kLaboratoryRoom));
	}
}

// Java: private static void useType(Class<? extends Room> type) (:141-152)
void SpecialRoom::useType(const spd::Class* type) {
	floorSpecials.remove(type);
	const spd::ArrayList<const spd::Class*> crystal = crystalKeySpecials();
	if (crystal.contains(type)) {
		floorSpecials.removeAll(crystal);
	}
	const spd::ArrayList<const spd::Class*> potion = potionSpawnRooms();
	if (potion.contains(type)) {
		floorSpecials.removeAll(potion);
	}
	if (runSpecials.remove(type)) {
		runSpecials.add(type);
	}
}

// Java: public static void resetPitRoom(int depth) (:154-156)
void SpecialRoom::resetPitRoom(int depth) {
	if (pitNeededDepth_ == depth) pitNeededDepth_ = -1;
}

// Java: public static SpecialRoom createRoom() (:158-190)
spd::Ref<SpecialRoom> SpecialRoom::createRoom() {
	if (Dungeon::depth == pitNeededDepth_) {
		pitNeededDepth_ = -1;
		const spd::Class* pit = roomClass(kPitRoom);
		useType(pit);
		return instantiateRoom(pit);
	} else if (floorSpecials.contains(roomClass(kLaboratoryRoom))) {
		const spd::Class* lab = roomClass(kLaboratoryRoom);
		useType(lab);
		return instantiateRoom(lab);
	} else {
		if (Dungeon::bossLevel(javaAdd(Dungeon::depth, 1))) {
			floorSpecials.remove(roomClass(kWeakFloorRoom));
		}

		// 60% chance for front of queue, 30% for next, 10% for one after
		const float weights[] = {6, 3, 1};
		int index = Random::chances(weights, 3);
		while (index >= floorSpecials.size()) index--;
		if (index < 0) {
			// Java: floorSpecials.get(-1) -> ArrayIndexOutOfBoundsException.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"SpecialRoom::createRoom: empty floorSpecials");
		}

		const spd::Class* type = floorSpecials.get(index);
		spd::Ref<SpecialRoom> r = instantiateRoom(type);

		// Java: if (r instanceof WeakFloorRoom). WeakFloorRoom has no
		// subclasses and type is exactly the selected class, so identity is
		// equivalent to instanceof.
		if (type == roomClass(kWeakFloorRoom)) {
			pitNeededDepth_ = javaAdd(Dungeon::depth, 1);
		}

		useType(type);
		return r;
	}
}

// Java: public static void restoreRoomsFromBundle(Bundle bundle) (:195-206)
void SpecialRoom::restoreRoomsFromBundle(spd::Bundle& bundle) {
	runSpecials.clear();
	if (bundle.contains(ROOMS)) {
		for (spd::Class* type : bundle.getClassArray(ROOMS)) {
			runSpecials.add(type);
		}
	} else {
		initForRun();
		// Java: ShatteredPixelDungeon.reportException(new Exception(...))
		spd::javaLog("SpecialRoom: specials array didn't exist!");
	}
	pitNeededDepth_ = bundle.getInt(PIT);
}

// Java: public static void storeRoomsInBundle(Bundle bundle) (:208-211)
void SpecialRoom::storeRoomsInBundle(spd::Bundle& bundle) {
	const std::vector<const spd::Class*> classes = runSpecials.toArray();
	bundle.putClassArray(ROOMS, classes.empty() ? nullptr : classes.data(),
	                     classes.size());
	bundle.putInt(PIT, pitNeededDepth_);
}

// ---------------------------------------------------------------------------
// Type test and factory table
// ---------------------------------------------------------------------------

bool SpecialRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       Room::isInstanceOf(javaClassName);
}

bool SpecialRoom::registerRoomFactory(const char* javaName,
                                      SpecialRoom* (*factory)()) {
	if (javaName == nullptr || javaName[0] == '\0' || factory == nullptr) {
		return false;
	}
	return roomFactories().emplace(javaName, factory).second;
}

bool SpecialRoom::hasRoomFactory(const char* javaName) {
	return javaName != nullptr &&
	       roomFactories().find(javaName) != roomFactories().end();
}

void SpecialRoom::clearRoomFactoriesForTest() {
	roomFactories().clear();
}

// Java: Reflection.newInstance(type) inside createRoom().
spd::Ref<SpecialRoom> SpecialRoom::instantiateRoom(const spd::Class* type) {
	if (type == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpecialRoom::instantiateRoom: null class (unknown save entry)");
	}
	const auto it = roomFactories().find(type->name);
	if (it == roomFactories().end()) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"%s is not ported (no SpecialRoom factory registered)",
			type->name);
	}
	SpecialRoom* const room = it->second();
	if (room == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpecialRoom::instantiateRoom: factory for %s returned null",
			type->name);
	}
	if (std::strcmp(room->javaClassName(), type->name) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"SpecialRoom::instantiateRoom: %s built %s", type->name,
			room->javaClassName());
	}
	return spd::Ref<SpecialRoom>(room);
}

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
