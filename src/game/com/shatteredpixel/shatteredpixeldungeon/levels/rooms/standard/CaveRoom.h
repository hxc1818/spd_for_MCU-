// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CaveRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CaveRoom.java (81 lines)
//
// WHAT THIS IS: a cave patch room. The wall patch scales with the room area
// (~30% at 4x4 up to ~60% at 18x18), clusters in 3x3 blobs, guarantees a path
// only when the room has doors, and cleans diagonal edges.
//
// GUARDED (unported dependency, loud fallback):
//   * Java extends PatchRoom, which is not ported at 552dd2c. This class
//     derives directly from StandardRoom and keeps every override that does
//     not need PatchRoom's `patch` array; setupPatch()/fillPatch() refuse
//     loudly instead of guessing. Once PatchRoom is ported this class should
//     extend it again and the fallbacks become the real overrides.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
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

class CaveRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CaveRoom";

	CaveRoom();

	// Java: @Override public float[] sizeCatProbs() (:30-33)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight()/minWidth() (:35-43)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void paint(Level level) (:70-80)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:45-68). Plain methods here because
	// PatchRoom is not ported yet; bodies are Java's so the eventual base can
	// adopt them unchanged.
	float fill();
	int clustering();
	bool ensurePath();
	bool cleanEdges();

	// Java's PatchRoom.setupPatch(Level) / fillPatch(Level, int) -- loud
	// fallbacks while the `patch` array does not exist.
	void setupPatch(Level& level);
	void fillPatch(Level& level, int terrain);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
