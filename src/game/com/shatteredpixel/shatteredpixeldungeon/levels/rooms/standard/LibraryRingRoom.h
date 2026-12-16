// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.LibraryRingRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/LibraryRingRoom.java (79 lines)
//
// WHAT THIS IS: a library room shaped as a ring: the perimeter is a wall, one
// inset is bookcases, then an empty corridor, then an inner bookcase block.
// Giant rooms carve a cross through the middle so the ring is still reachable.
//
// RESIZE DEVIATION: Java overrides Rect.resize() to force even dimensions for
// GIANT rooms. In this port Rect::resize is NON-virtual (Rect.h), and
// Room::setSize calls it through a Room, so a C++ override could never be
// dispatched -- exactly like Level::addRespawner(). The method is still ported
// with Java's name and body so the logic exists and is directly testable, but
// it is a SHADOW, not an override: integration must add a virtual hook to
// Rect/Room if the adjustment is to run during level generation.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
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

class LibraryRingRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"LibraryRingRoom";

	LibraryRingRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit LibraryRingRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public int minWidth()/minHeight() (:33-41)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:43-46)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public Rect resize(int w, int h) (:48-57). NOT an
	// override here -- Rect::resize is non-virtual; see the header note.
	spd::game::com::watabou::utils::Rect& resize(int w, int h);

	// Java: @Override public void paint(Level level) (:59-77)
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
