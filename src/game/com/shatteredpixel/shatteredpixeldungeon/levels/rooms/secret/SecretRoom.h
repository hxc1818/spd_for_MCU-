// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretRoom.java (124 lines)
//
// WHAT THIS IS: the abstract base of the hidden rooms. It owns the shuffled
// per-run secret queue, the per-region budget of secret rooms (2..3 base, with
// the fractional chance for one more), the per-floor split of that budget, and
// the save/restore of both.
//
// REPRESENTATION DECISIONS (same as SpecialRoom)
//   * `Class<? extends SecretRoom>` is `const spd::Class*`; the queue is
//     compared by identity and serialised with Bundle's class arrays.
//   * createRoom() constructs through SpecialRoom's C++ factory table
//     (Reflection replacement). None of the twelve concrete secret rooms is
//     ported yet, so a real run aborts loudly by Java name until they land.
//   * regionSecretsThisRun is a fixed int[5] like Java. Restore requires the
//     saved array to have at least the five region entries; a shorter array
//     would be an ArrayIndexOutOfBoundsException later in Java, so it is
//     rejected here with the same Java exception type.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

class SecretRoom : public special::SpecialRoom {
public:
	// Dotted Java name, shared with the painters' -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretRoom";

	// Java: public static ArrayList<Class<? extends SecretRoom>> runSecrets
	// (:43). Public and mutable exactly like Java.
	static spd::ArrayList<const spd::Class*> runSecrets;

	// Java: public static void initForRun() (:50-64)
	static void initForRun();
	// Java: public static int secretsForFloor(int depth) (:66-88)
	static int secretsForFloor(int depth);
	// Java: public static SecretRoom createRoom() (:90-101)
	static spd::Ref<SecretRoom> createRoom();

	// Java: public static void restoreRoomsFromBundle(Bundle) (:106-117) /
	// storeRoomsInBundle(Bundle) (:119-122)
	static void restoreRoomsFromBundle(spd::Bundle& bundle);
	static void storeRoomsInBundle(spd::Bundle& bundle);

	// -fno-rtti type test: true for SecretRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private static int[] regionSecretsThisRun = new int[5]; (:48)
	static int regionSecretsThisRun_[5];
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
