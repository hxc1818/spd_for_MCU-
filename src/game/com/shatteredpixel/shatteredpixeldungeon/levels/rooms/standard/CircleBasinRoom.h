// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleBasinRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CircleBasinRoom.java (118 lines) on PatchRoom.
//
// WHAT THIS IS: a circular water basin. Wall ring, ellipse floor, doors cut
// inward, an inner chasm ellipse, a cross of EMPTY_SP walkways, an optional
// centre plinth, and finally a water patch clipped to the floor. PatchRoom owns
// the patch generation; paint() walks the patch and turns EMPTY floor into
// WATER, decorating a wall neighbour above it.
//
// RESIZE: Java's Room.resize override is virtual; C++ Rect::resize is NOT
// virtual, so this member SHADOWS it only for calls on a CircleBasinRoom
// static type (Room::setSizeWithLimit calls through Room and misses it). This
// is a documented representation limitation, not a behaviour change we
// introduced.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// PatchRoom's forwarded DeferSizeCat tag and calls setSizeCat() once --
// Java's virtual instance initialiser consumes exactly one draw
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class CircleBasinRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CircleBasinRoom";

	CircleBasinRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = PatchRoom::DeferSizeCat;
	explicit CircleBasinRoom(DeferSizeCat tag) : PatchRoom(tag) {}

public:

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
	// Java's PatchRoom template hooks (:52-70).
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
