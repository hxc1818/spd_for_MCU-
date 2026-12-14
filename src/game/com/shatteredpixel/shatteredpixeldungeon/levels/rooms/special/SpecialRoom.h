// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SpecialRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/SpecialRoom.java (212 lines)
//
// WHAT THIS IS: the abstract base of the one-door "special" rooms and the
// per-run/per-floor pools that pick them. It owns Java's size limits (5..10),
// the single connection per direction, the cached entrance Door, the
// entrance Bundle entry, and the two static queues (runSpecials/floorSpecials)
// with their crystal-key and potion-room de-duplication.
//
// REPRESENTATION DECISIONS
//   * Java's `Class<? extends Room>` becomes `const spd::Class*`, the same
//     class handle Bundle uses (Bundle::getClassArray/putClassArray). Identity
//     comparison is Java's Class identity because the registry stores one
//     entry per name.
//   * Java instantiates through Reflection.newInstance(). C++ has no
//     reflection, so concrete rooms register a factory here with
//     registerRoomFactory(); this is also the test seam while the concrete
//     family is unported. Selecting a class with no factory aborts loudly with
//     its Java name (UnsupportedOperationException) rather than returning a
//     fake room that cannot paint.
//   * `entrance()` caches like Java but is const (storeInBundle is const in
//     C++); the cache field is mutable. It is a Ref<Door> because the Door is
//     shared with Room::connected, exactly like Java's shared reference.
//
// UNPORTED CONCRETE ROOMS: none of the 19 special rooms (nor LaboratoryRoom
// / PitRoom) is ported yet, so createRoom() always reaches an unported entry
// until they land. RegularLevel::initRooms() still aborts at EntranceRoom
// first, and no test constructs a special room, so no caller needs a null
// fallback; the painters only ask `isInstanceOf(...SpecialRoom)`, which this
// class answers for every concrete subclass.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class SpecialRoom : public Room {
public:
	// Dotted Java name, shared with the painters' -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"SpecialRoom";

	// Java: public static ArrayList<Class<? extends Room>> runSpecials (:
	// 106) / floorSpecials (:107). Public and mutable exactly like Java.
	static spd::ArrayList<const spd::Class*> runSpecials;
	static spd::ArrayList<const spd::Class*> floorSpecials;

	// Java: public static final ArrayList<Class<? extends SpecialRoom>>
	// CRYSTAL_KEY_SPECIALS (:97-99). Java's field is a list object built once;
	// we resolve it on demand so no static-initialisation order can run before
	// the class registry is populated. Callers only read it.
	static spd::ArrayList<const spd::Class*> crystalKeySpecials();

	// Java: @Override public int minWidth() (:37) / maxWidth (:38) /
	// minHeight (:41) / maxHeight (:44)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public int maxConnections(int direction) (:47-49)
	int maxConnections(int direction) const override;

	// Java: public Door entrance() (:53-62). Lazily caches the first
	// connected Door; null while there is no connection (or the first
	// connection has a null Door, which Java also re-checks every call).
	spd::Ref<Door> entrance() const;

	// Java: @Override public void storeInBundle(Bundle) (:67-72)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle) (:75-80)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static void initForRun() (:111-129)
	static void initForRun();
	// Java: public static void initForFloor() (:131-139)
	static void initForFloor();
	// Java: public static void resetPitRoom(int depth) (:154-156)
	static void resetPitRoom(int depth);
	// Java: public static SpecialRoom createRoom() (:158-190)
	static spd::Ref<SpecialRoom> createRoom();

	// Java: public static void restoreRoomsFromBundle(Bundle) (:195-206) /
	// storeRoomsInBundle(Bundle) (:208-211)
	static void restoreRoomsFromBundle(spd::Bundle& bundle);
	static void storeRoomsInBundle(spd::Bundle& bundle);

	// -fno-rtti type test: true for SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// ------------------------------------------------- C++ factory table
	// Replacement for Java's Reflection.newInstance(Class). Concrete rooms
	// call this at static-init time (their translation unit must be linked,
	// as with any registration); tests register stand-ins while the family is
	// unported. Duplicate names keep the first registration (Bundle's policy).
	static bool registerRoomFactory(const char* javaName,
	                                SpecialRoom* (*factory)());
	static bool hasRoomFactory(const char* javaName);
	// Test seam: forget every registered factory.
	static void clearRoomFactoriesForTest();

protected:
	// Java: Reflection.newInstance(type). The factory must return an object
	// whose javaClassName() is type->name, exactly Java's runtime class.
	static spd::Ref<SpecialRoom> instantiateRoom(const spd::Class* type);

private:
	// Java: private static void useType(Class<? extends Room> type) (:141-152)
	static void useType(const spd::Class* type);

	// Java: private Door entrance; (:51). Mutable for the const accessor.
	mutable spd::Ref<Door> entrance_;

	// Java: private static int pitNeededDepth = -1; (:109)
	static int pitNeededDepth_;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
