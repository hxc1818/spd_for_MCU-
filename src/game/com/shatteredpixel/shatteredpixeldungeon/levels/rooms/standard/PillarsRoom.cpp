// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PillarsRoom
// (SPN v4.0.3). See PillarsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PillarsRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
PillarsRoom::PillarsRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:31-34)
int PillarsRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:36-39)
int PillarsRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{9, 3, 1}; }
// (:41-44)
std::array<float, 3> PillarsRoom::sizeCatProbs() const {
	return {9.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:46-105)
void PillarsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PillarsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	int minDim = spd::Math::min(width(), height());

	// 2 pillars. Java's || is short-circuit: the Int(2) draw only happens when
	// minDim != 7 and the category is NORMAL.
	bool twoPillars = minDim == 7;
	if (!twoPillars && sizeCat == &SizeCategory::NORMAL) {
		twoPillars = Random::Int(2) == 0;
	}

	if (twoPillars) {
		int pillarInset = minDim >= 11 ? 2 : 1;
		int pillarSize = ((minDim - 3) / 2) - pillarInset;

		int pillarX;
		int pillarY;
		if (Random::Int(2) == 0) {
			pillarX = Random::IntRange(left + 1 + pillarInset,
			                           right - pillarSize - pillarInset);
			pillarY = top + 1 + pillarInset;
		} else {
			pillarX = left + 1 + pillarInset;
			pillarY = Random::IntRange(top + 1 + pillarInset,
			                           bottom - pillarSize - pillarInset);
		}

		// first pillar
		Painter::fill(level, pillarX, pillarY, pillarSize, pillarSize,
		              Terrain::WALL);

		// invert for second pillar
		pillarX = right - (pillarX - left + pillarSize - 1);
		pillarY = bottom - (pillarY - top + pillarSize - 1);
		Painter::fill(level, pillarX, pillarY, pillarSize, pillarSize,
		              Terrain::WALL);

		// 4 pillars
	} else {
		int pillarInset = minDim >= 12 ? 2 : 1;
		int pillarSize = (minDim - 6) / (pillarInset + 1);

		float xSpaces =
			static_cast<float>(width() - 2 * pillarInset - pillarSize - 2);
		float ySpaces =
			static_cast<float>(height() - 2 * pillarInset - pillarSize - 2);
		float minSpaces = spd::Math::min(xSpaces, ySpaces);

		// Java: Math.round(Random.Float() * minSpaces) / minSpaces. Math.round
		// is floor(x+0.5); the division is float because minSpaces is float.
		// The dimensions are >= 7 here, so minSpaces is never 0.
		float percentSkew =
			static_cast<float>(spd::Math::round(Random::Float() * minSpaces)) /
			minSpaces;

		// top-left, skews right
		Painter::fill(
			level,
			left + 1 + pillarInset + spd::Math::round(percentSkew * xSpaces),
			top + 1 + pillarInset, pillarSize, pillarSize, Terrain::WALL);

		// top-right, skews down
		Painter::fill(
			level, right - pillarSize - pillarInset,
			top + 1 + pillarInset + spd::Math::round(percentSkew * ySpaces),
			pillarSize, pillarSize, Terrain::WALL);

		// bottom-right, skews left
		Painter::fill(
			level,
			right - pillarSize - pillarInset -
				spd::Math::round(percentSkew * xSpaces),
			bottom - pillarSize - pillarInset, pillarSize, pillarSize,
			Terrain::WALL);

		// bottom-left, skews up
		Painter::fill(
			level, left + 1 + pillarInset,
			bottom - pillarSize - pillarInset -
				spd::Math::round(percentSkew * ySpaces),
			pillarSize, pillarSize, Terrain::WALL);
	}
}

const char* PillarsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PillarsRoom",
	PillarsRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
