// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicWellRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/MagicWellRoom.java (62 lines)
//
// WHAT THIS IS: the well room. It walls itself, puts a WELL at the centre,
// seeds one of the two well-water blobs there (or the caller's override),
// locks the entrance and adds an IronKey to the level's spawn list.
//
// PORTED IN FULL: paint() (:42-61), including the two private statics
// WATERS (:37-38) and the public overrideWater field (:40).
//
// REPRESENTATION DECISIONS
//   * Java's `Class<? extends WellWater> overrideWater` and its WATERS array
//     become registry entries (`const spd::Class*`), resolved by their dotted
//     Java names. WaterOfAwareness and WaterOfHealth ARE ported and registered
//     in this worktree, so the whole paint() can run headlessly.
//   * `WellWater.seed(...)` is Blob's static seed inherited by WellWater; C++
//     calls it qualified on Blob (static members are not polymorphic).
//
// UNPORTED DEPENDENCIES: none for paint(). The level state it touches
// (`blobs`, `addItemToSpawn`) is ported.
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

class MagicWellRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"MagicWellRoom";

	MagicWellRoom() = default;
	~MagicWellRoom() override = default;

	// Java: public Class<?extends WellWater> overrideWater = null; (:40).
	// The registry entry (spd::Class, see compat/Bundle.h); nullptr is Java's
	// null. Public and mutable exactly like Java.
	const spd::Class* overrideWater = nullptr;

	// Java: public void paint( Level level ) (:42-61)
	void paint(Level& level) override;

	// -fno-rtti type test: true for MagicWellRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
