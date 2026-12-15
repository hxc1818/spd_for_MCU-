// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/ChasmRoom.java (96 lines)
//
// WHAT THIS IS: a chasm patch room. The patch becomes CHASM; merging with
// another ChasmRoom (or a PlatformRoom) fills the seam with chasm and opens the
// shared door tile back to floor.
//
// GUARDED (unported dependency, loud fallback):
//   * Java extends PatchRoom, which is not ported at 552dd2c. This class
//     derives directly from StandardRoom, ports merge() (it needs no patch
//     array) and the geometry overrides, and refuses loudly in
//     setupPatch()/fillPatch() instead of guessing. PlatformRoom is likewise
//     unported: its name is tested through isInstanceOf, so the branch simply
//     cannot match yet.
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

class ChasmRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"ChasmRoom";

	ChasmRoom();

	// Java: @Override public float[] sizeCatProbs() (:32-35)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight()/minWidth() (:37-45)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                    int mergeTerrain) (:72-81)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& merge,
	           int mergeTerrain) override;

	// -fno-rtti type test: `instanceof ChasmRoom` in merge().
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: @Override public void paint(Level level) (:83-94)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:47-70). Plain methods here because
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
