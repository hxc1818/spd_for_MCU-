// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretWellRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretWellRoom.java (71 lines)
//
// WHAT THIS IS: a hidden room with a well of awareness or health on the side
// opposite the entrance, reached by a plain line of floor over a chasm patch.
//
// PORTED
//   * canConnect(Point): refuses connections next to the corners.
//   * paint(): the WALL fill, the well position from the entrance edge, the
//     3x3 CHASM patch, the floor line, the WELL tile, seeding one of the two
//     well-water blobs, and the HIDDEN entrance.
//
// REPRESENTATION DECISIONS
//   * Java's Class<?>[] WATERS array is a local array of registry entries
//     (spd::Class*) so Random.element() makes the exact same single draw.
//     Blob.seed() then resolves the class through the registry, exactly like
//     Java's Reflection.
//   * Java's `Point well;` assigned in every branch becomes a helper that
//     returns a fresh Point (the port never copy-assigns Point).
//
// UNPORTED DEPENDENCIES: none of the classes named by paint() is missing.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

class SecretWellRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretWellRoom";

	SecretWellRoom() = default;
	~SecretWellRoom() override = default;

	// Java's canConnect(Point) OVERRIDES a base method that the port's Room
	// declares non-virtual, so this is a C++ SHADOW with the same signature
	// (the documented does-not-override pattern). The using-declaration keeps
	// Java's other canConnect overloads visible.
	using Room::canConnect;
	// Java: @Override public boolean canConnect(Point p) (:38-42)
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Java: public void paint(Level level) (:44-70)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretWellRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
