// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.LibraryRingRoom
// (SPN v4.0.3). See LibraryRingRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryRingRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
LibraryRingRoom::LibraryRingRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 9); }
// (:33-35)
int LibraryRingRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 9);
}

// Java: @Override public int minHeight() (:38-40)
int LibraryRingRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 9);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 2, 1}; }
// (:43-46)
std::array<float, 3> LibraryRingRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: @Override public Rect resize(int w, int h) (:48-57)
//
// SHADOW, not override: Rect::resize is non-virtual in this port, so
// Room::setSize() cannot reach this body. It is kept with Java's exact logic
// for direct callers and tests; see the header note.
spd::game::com::watabou::utils::Rect& LibraryRingRoom::resize(int w, int h) {
	spd::game::com::watabou::utils::Rect::resize(w, h);
	if (sizeCat == &SizeCategory::GIANT) {
		if (width() % 2 == 1) right--;
		if (height() % 2 == 1) bottom--;
	}
	return *this;
}

// Java: @Override public void paint(Level level) (:59-77)
void LibraryRingRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::BOOKSHELF);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	Painter::fill(level, *this, 4, Terrain::BOOKSHELF);

	if (sizeCat == &SizeCategory::GIANT) {
		// always round down
		Point c((left + right) / 2, (top + bottom) / 2);
		Painter::fill(level, c.x - 4, c.y, 10, 2, Terrain::EMPTY);
		Painter::fill(level, c.x, c.y - 4, 2, 10, Terrain::EMPTY);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LibraryRingRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 2, Terrain::EMPTY);
	}
}

const char* LibraryRingRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"LibraryRingRoom",
	LibraryRingRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
