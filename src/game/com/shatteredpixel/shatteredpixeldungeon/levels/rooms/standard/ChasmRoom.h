// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/ChasmRoom.java (96 lines) on PatchRoom.
//
// WHAT THIS IS: a chasm patch room. The patch becomes CHASM; merging with
// another ChasmRoom (or a PlatformRoom) fills the seam with chasm and opens the
// shared door tile back to floor. PatchRoom owns the patch generation; paint is
// Java's setupPatch + fillPatch(CHASM). PlatformRoom is unported, so that merge
// branch is tested through isInstanceOf by name and simply cannot match yet.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// PatchRoom's forwarded DeferSizeCat tag and calls setSizeCat() once --
// Java's virtual instance initialiser consumes exactly one draw
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class ChasmRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"ChasmRoom";

	ChasmRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = PatchRoom::DeferSizeCat;
	explicit ChasmRoom(DeferSizeCat tag) : PatchRoom(tag) {}

public:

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
	// Java's PatchRoom template hooks (:47-70).
	float fill() const override;
	int clustering() const override;
	bool ensurePath() const override;
	bool cleanEdges() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
