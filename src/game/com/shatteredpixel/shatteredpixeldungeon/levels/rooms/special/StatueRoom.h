// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StatueRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/StatueRoom.java (74 lines)
//
// WHAT THIS IS: the locked statue room. A walled empty room whose entrance is
// locked with an iron key (spawned elsewhere on the floor); a row of statues
// lines the wall opposite the door and one animated statue stands guard in
// front of it.
//
// PORTED: the whole paint layout, the door lock + IronKey spawn, and the
// Statue.random() placement. Statue itself is ported (its own header documents
// its stubs); the random() draw runs through Generator and may abort where a
// weapon family is unported, exactly like Java's own loud paths.
//
// REPRESENTATION DECISIONS: none beyond the base class's -- the room is a
// straight translation of the Java body, with Java's mutable cx/cy locals.
//
// UNPORTED DEPENDENCIES: none specific to this room beyond what Statue.h /
// Level::addItemToSpawn already document.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class StatueRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"StatueRoom";

	StatueRoom() = default;
	~StatueRoom() override = default;

	// Java: public void paint( Level level ) (:34-73)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for StatueRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
