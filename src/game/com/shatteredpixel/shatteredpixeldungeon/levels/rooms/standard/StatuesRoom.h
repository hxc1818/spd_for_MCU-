// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatuesRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StatuesRoom.java (110 lines)
//
// WHAT THIS IS: a standard room tiled with statue-cornered decorative blocks,
// each optionally holding a pedestal (or the entrance/exit when it is a single
// block).
//
// CARPET DEPENDENCY: tiles/custom/Carpet is not ported at 552dd2c, so the
// cosmetic carpet/override entries are omitted (documented at each site in the
// .cpp). The terrain writes -- CUSTOM_DECO_EMPTY, STATUE, REGION_DECO,
// ENTRANCE and EXIT -- are complete.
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

class StatuesRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"StatuesRoom";

	StatuesRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit StatuesRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public int minWidth()/minHeight() (:33-40)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:43-45)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:48-109)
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
