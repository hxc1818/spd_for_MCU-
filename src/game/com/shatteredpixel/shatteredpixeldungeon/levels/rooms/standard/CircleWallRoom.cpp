// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleWallRoom
// (SPN v4.0.3). See CircleWallRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleWallRoom.h"

#include "compat/compat.h"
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

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
CircleWallRoom::CircleWallRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 3, 1}; }
// (:31-33)
std::array<float, 3> CircleWallRoom::sizeCatProbs() const {
	return {0.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:36-51)
void CircleWallRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CircleWallRoom::paint(): connected room has no Door yet");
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

	Painter::fillEllipse(level, *this, 3, Terrain::WALL);
}

const char* CircleWallRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredCircleWallRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"CircleWallRoom",
	CircleWallRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
