// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRoom
// (SPN v4.0.3). See VaultRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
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

using spd::game::com::watabou::utils::Random;

namespace {

// Java: private static ArrayList<Class<?extends VaultRoom>> rooms (:61-77).
// Kept as the dotted JVM names, exactly the registry keys.
constexpr const char* kRoomNames[] = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultRingRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultCrossRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultQuadrantsRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultRingsRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultEnemyCenterRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultHallwayRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultLongRingsRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultCircleRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultAlternatingFireRoom",
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultLasersRoom",
};

// Java: private static float[] chances = new float[0]; (:79). Kept EMPTY until
// setupChances() runs, so the first createRoom() call takes Java's
// chances() == -1 path without consuming a draw.
std::vector<float>& chances() {
	static std::vector<float> value;
	return value;
}

}  // namespace

// Java: the class has no explicit constructor; StandardRoom's instance
// initialiser { setSizeCat(); } dispatches to sizeCatProbs() below. Deferred so
// the override table is used with exactly one draw.
VaultRoom::VaultRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 1, 0}; }
std::array<float, 3> VaultRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public int minHeight() { return 11; } (and the three
// siblings). The comment in Java says the room is "always 'large', with a
// static size of 9x9 internally" -- 11x11 including the walls.
int VaultRoom::minHeight() const { return 11; }
int VaultRoom::maxHeight() const { return 11; }
int VaultRoom::minWidth() const { return 11; }
int VaultRoom::maxWidth() const { return 11; }

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) { return false; }
bool VaultRoom::canMerge(Level& l, Room& other,
                         const spd::game::com::watabou::utils::Point& p,
                         int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

// Java: @Override public int sizeFactor() { return 1; } -- SHADOW, NOT
// OVERRIDE (StandardRoom.h is non-virtual), see the header.
int VaultRoom::sizeFactor() const { return 1; }

// Java: public static void setupChances() { chances = new float[]{2,2,2,2,2,
//                                                                 1,1,1,1,1}; }
void VaultRoom::setupChances() {
	chances() = {2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
}

// Java: public static VaultRoom createRoom() (:85-93)
VaultRoom* VaultRoom::createRoom() {
	// Java's empty array returns -1 WITHOUT drawing a float (sum <= 0).
	int idx = chances().empty()
	              ? -1
	              : Random::chances(chances().data(),
	                                static_cast<int>(chances().size()));
	if (idx == -1) {
		setupChances();
		idx = Random::chances(chances().data(),
		                      static_cast<int>(chances().size()));
	}
	if (idx < 0 || static_cast<size_t>(idx) >= chances().size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultRoom::createRoom(): Random.chances() returned %d", idx);
	}
	chances()[static_cast<size_t>(idx)] -= 1.0f;

	// Java: Reflection.newInstance(rooms.get(idx)).
	const char* const javaName = kRoomNames[idx];
	spd::Bundlable* const created = spd::newInstance(javaName);
	if (created == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultRoom::createRoom(): class %s is not registered", javaName);
	}
	// The registry entry under this exact name is a VaultRoom; verify the
	// runtime identity before trusting the downcast.
	VaultRoom* const room = static_cast<VaultRoom*>(created);
	if (std::strcmp(room->javaClassName(), javaName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"VaultRoom::createRoom(): entry %s built %s", javaName,
			room->javaClassName());
	}
	return room;
}

// -fno-rtti `instanceof VaultRoom`: the class-name chain test.
bool VaultRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* VaultRoom::javaClassName() const { return JAVA_CLASS_NAME; }

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
