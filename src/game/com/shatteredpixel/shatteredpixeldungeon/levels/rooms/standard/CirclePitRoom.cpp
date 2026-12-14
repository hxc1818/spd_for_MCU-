// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom
// (SPN v4.0.3). See CirclePitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CirclePitRoom.h"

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
CirclePitRoom::CirclePitRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(8, super.minWidth()); }
// (:33-35)
int CirclePitRoom::minWidth() const {
	return spd::Math::max(8, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:38-40)
int CirclePitRoom::minHeight() const {
	return spd::Math::max(8, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 2, 1}; }
// (:43-45)
std::array<float, 3> CirclePitRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:48-105)
void CirclePitRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CirclePitRoom::paint(): connected room has no Door yet");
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

	Painter::fillEllipse(level, *this, 3, Terrain::CHASM);

	// 50/100% chance based on size
	if (sizeCat != &SizeCategory::NORMAL && Random::Int(4 - sizeFactor()) == 0) {
		// Java's `while (true)` is a do-once block: every path breaks at the
		// bottom. Kept literal so the port reads like the source.
		while (true) {
			// draw line from center (plus or minus one in each DIR) to side
			Point center = this->center();
			center.x += Random::IntRange(-1, 1);
			center.y += Random::IntRange(-1, 1);

			Point edge(center);
			switch (Random::Int(4)) {
			case 0:
				edge.x = left;
				break;
			case 1:
				edge.y = top;
				break;
			case 2:
				edge.x = right;
				break;
			case 3:
				edge.y = bottom;
				break;
			default:
				break;  // Java's switch has no default; Int(4) is 0..3.
			}

			bool valid = true;
			for (const auto& entry : connected.entries()) {
				if (entry.value == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"CirclePitRoom::paint(): connected room has no Door "
						"yet");
				}
				if (entry.value->equals(edge)) {
					valid = false;
				}
			}

			if (valid) {
				Painter::drawLine(level, edge, center, Terrain::REGION_DECO_ALT);
				Painter::drawInside(level, *this, edge, 1, Terrain::EMPTY_SP);
				Painter::set(level, edge, Terrain::WALL);
			}
			break;
		}
	}
}

const char* CirclePitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom",
	CirclePitRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
