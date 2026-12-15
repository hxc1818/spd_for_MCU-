// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleBasinRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CircleBasinRoom.java (118 lines)
//
// WHAT THIS IS: a circular water basin. Wall ring, ellipse floor, doors cut
// inward, an inner chasm ellipse, a cross of EMPTY_SP walkways, an optional
// centre plinth, and finally a water patch clipped to the floor.
//
// GUARDED (unported dependency, loud fallback):
//   * Java extends PatchRoom, which is not ported at 552dd2c. This class
//     derives directly from StandardRoom, ports everything up to the patch
//     (including resize), and refuses loudly in setupPatch() instead of
//     guessing at the water patch.
//
// RESIZE: Java's Room.resize override is virtual; C++ Rect::resize is NOT
// virtual, so this member SHADOWS it only for calls on a CircleBasinRoom
// static type (Room::setSizeWithLimit calls through Room and misses it). This
// is a documented representation limitation, not a behaviour change we
// introduced.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class CircleBasinRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CircleBasinRoom";

	CircleBasinRoom();

	// Java: @Override public int minWidth() { return sizeCat.minDim+1; }
	// (:32-37)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:39-42)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public Rect resize(int w, int h) (:44-50)
	// C++ SHADOW of the non-virtual Rect::resize (see the header note).
	spd::game::com::watabou::utils::Rect& resize(int w, int h);

	// Java: @Override public void paint(Level level) (:72-116)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:52-70). Plain methods here because
	// PatchRoom is not ported yet; bodies are Java's so the eventual base can
	// adopt them unchanged.
	float fill();
	int clustering();
	bool ensurePath();
	bool cleanEdges();

	// Java's PatchRoom.setupPatch(Level) -- loud fallback.
	void setupPatch(Level& level);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
