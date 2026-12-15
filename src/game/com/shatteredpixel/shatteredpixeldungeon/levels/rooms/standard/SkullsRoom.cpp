// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom
// (SPN v4.0.3). See SkullsRoom.h (including the duplication note).
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SkullsRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using painters::Painter;

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
SkullsRoom::SkullsRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:31-33)
int SkullsRoom::minWidth() const {
	return spd::Math::max(7, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:36-38)
int SkullsRoom::minHeight() const {
	return spd::Math::max(7, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 3, 1}; }
// (:41-43)
std::array<float, 3> SkullsRoom::sizeCatProbs() const {
	return {0.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:46-64)
void SkullsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 2, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"SkullsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		if (entry.value->x == left || entry.value->x == right) {
			Painter::drawInside(level, *this, *entry.value, width() / 2,
			                    Terrain::EMPTY);
		} else {
			Painter::drawInside(level, *this, *entry.value, height() / 2,
			                    Terrain::EMPTY);
		}
	}

	Painter::fillEllipse(level, *this, 4, Terrain::STATUE);
	Painter::fillEllipse(level, *this, 6, Terrain::WALL);
}

const char* SkullsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredSkullsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom",
	SkullsRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
