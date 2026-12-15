// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatueLineRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/StatueLineRoom.java (109 lines)
//
// WHAT THIS IS: an empty standard room that places a line of decoration along
// the wall least used by doors, then cuts each door's corridor inward.
// decoTerrain() is the subclass hook (RegionDecoLineRoom overrides it in Java).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class StatueLineRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"StatueLineRoom";

	// Java: @Override public int minWidth()/minHeight() (:34-41)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:49-86)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int decoTerrain() (:88-90)
	virtual int decoTerrain();

private:
	// Java: private static final Integer N = 0, E = 1, S = 2, W = 3; (:43-46)
	static constexpr int N = 0;
	static constexpr int E = 1;
	static constexpr int S = 2;
	static constexpr int W = 3;

	// Java: private void fillAlongSide(Integer side, Level level) (:92-107)
	void fillAlongSide(int side, Level& level);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
