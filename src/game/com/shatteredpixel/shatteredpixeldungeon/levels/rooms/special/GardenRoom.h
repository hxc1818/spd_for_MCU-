// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.GardenRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/GardenRoom.java (74 lines)
//
// WHAT THIS IS: the overgrown garden. It walls itself, lays a high-grass ring
// around a grass interior, locks the entrance, adds an IronKey, rolls for one
// or two herb bushes, and finally covers the interior with a Foliage light
// blob.
//
// PORTED
//   * the terrain painting, the locked entrance and the IronKey (:38-43);
//   * the bush roll and both plantPos() draws (:45-53, :67-73);
//   * the Foliage block (:55-64) in full: the existing blob is reused (with
//     Java's ClassCastException when the registry entry holds another type),
//     every interior cell is seeded, and the blob is put back into
//     level.blobs. Foliage IS ported and registered in this worktree.
//
// UNPORTED DEPENDENCY (a TODO at the exact call sites in the .cpp)
//   * Level::plant(Plant.Seed, int) is not ported (Level.h documents it).
//     The seed objects and their positions are still built in Java's order so
//     every RNG draw survives; only the placement is missing.
//
// REPRESENTATION DECISIONS
//   * Java's `(Foliage)level.blobs.get(Foliage.class)` is a checked downcast:
//     the port asks isInstanceOf() first and refuses with a
//     ClassCastException otherwise (no RTTI).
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

class GardenRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"GardenRoom";

	GardenRoom() = default;
	~GardenRoom() override = default;

	// Java: public void paint( Level level ) (:36-65)
	void paint(Level& level) override;

	// -fno-rtti type test: true for GardenRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private int plantPos( Level level ) (:67-73). Draws one random
	// point until it lands on a cell without a plant.
	int plantPos(Level& level);
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
