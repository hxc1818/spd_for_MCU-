// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.FissureRoom
// (SPN v4.0.3). See FissureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/FissureRoom.h"

#include <cmath>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
FissureRoom::FissureRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{6, 3, 1}; }
// (:33-36)
std::array<float, 3> FissureRoom::sizeCatProbs() const {
	return {6.0f, 3.0f, 1.0f};
}

// Java: @Override public int minHeight() { return Math.max(5, super.minHeight()); }
// (:38-41)
int FissureRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public int minWidth() (:43-46)
int FissureRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public void paint(Level level) (:48-80)
void FissureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"FissureRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	if (square() <= 25) {
		// just fill in one tile if the room is tiny
		const Point p = center();
		Painter::set(level, p.x, p.y, Terrain::CHASM);
	} else {
		const int smallestDim = spd::Math::min(width(), height());
		const int floorW =
			spd::Math::toInt(spd::Math::sqrt(static_cast<double>(smallestDim)));
		// chance for a tile at the edge of the floor to remain a floor tile
		float edgeFloorChance = std::fmod(
			static_cast<float>(spd::Math::sqrt(static_cast<double>(smallestDim))),
			1.0f);
		// the wider the floor the more edge chances tend toward 50%
		edgeFloorChance =
			(edgeFloorChance + (floorW - 1) * 0.5f) / static_cast<float>(floorW);

		for (int i = top + 2; i <= bottom - 2; i++) {
			for (int j = left + 2; j <= right - 2; j++) {
				const int v = spd::Math::min(i - top, bottom - i);
				const int h = spd::Math::min(j - left, right - j);
				const int minVH = spd::Math::min(v, h);
				if (minVH > floorW ||
				    (minVH == floorW && Random::Float() > edgeFloorChance)) {
					Painter::set(level, j, i, Terrain::CHASM);
				}
			}
		}
	}
}

const char* FissureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredFissureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"FissureRoom",
	FissureRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
