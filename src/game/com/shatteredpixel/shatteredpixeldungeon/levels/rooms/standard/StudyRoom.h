// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StudyRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StudyRoom.java (91 lines)
//
// WHAT THIS IS: a bookshelf-lined study with a pedestal at its centre. LARGE
// studies also get four bookshelf pillars. The pedestal holds a prize item
// when the level has one, otherwise a random potion or scroll.
//
// NOT PORTED DEPENDENCY: Level::drop is still a loud stub in this build (Item
// and Heap placement is incomplete), so paint() aborts exactly where Java would
// place the item -- after the same RNG draws -- with a message naming it.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class StudyRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"StudyRoom";

	StudyRoom();

	// Java: @Override public int minWidth()/minHeight() (:35-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:45-47)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:50-90)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
