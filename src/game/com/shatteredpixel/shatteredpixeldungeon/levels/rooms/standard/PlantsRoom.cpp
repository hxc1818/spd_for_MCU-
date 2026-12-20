// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlantsRoom
// (SPN v4.0.3). See PlantsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlantsRoom.h"

#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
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
using plants::Plant;

namespace {

// Java: private static Plant.Seed randomSeed() (PlantsRoom.java:121-127).
// Generator is ported and every seed it can select has a C++ port; the cast
// back to Plant.Seed is guarded by isInstanceOf (the -fno-rtti pattern).
spd::Ref<Plant::Seed> randomSeed() {
	static constexpr const char* kSeedBase =
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
	static constexpr const char* kFirebloomSeed =
		"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed";

	spd::Ref<items::Item> result;
	do {
		result = items::Generator::randomUsingDefaults(
			items::Generator::Category::SEED);
		if (result == nullptr ||
		    !result->isInstanceOf(kSeedBase)) {
			spd::throwJavaException(
				"ClassCastException",
				"PlantsRoom::randomSeed(): Generator returned a non-seed");
		}
	} while (result->isInstanceOf(kFirebloomSeed));
	return std::static_pointer_cast<Plant::Seed>(result);
}

// Java: level.plant( randomSeed(), pos ) -- Level::plant is the real port now
// (Level.h): the grass rewrite, NO_HERBALISM, Seed::couch, the GameScene
// statics and the Lotus trigger all live there.
void plantSeed(Level& level, int pos) {
	const spd::Ref<Plant::Seed> seed = randomSeed();
	level.plant(*seed, pos);
}

}  // namespace

PlantsRoom::PlantsRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 5); }
// (:39-41)
int PlantsRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 5);
}

// Java: @Override public int minHeight() (:44-46)
int PlantsRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 5);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
// (:49-51)
std::array<float, 3> PlantsRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                   int mergeTerrain) (:54-61)
void PlantsRoom::merge(Level& l, Room& other,
                       const spd::game::com::watabou::utils::Rect& mergeRect,
                       int mergeTerrain) {
	if (mergeTerrain == Terrain::EMPTY &&
	    (other.isInstanceOf(JAVA_CLASS_NAME) ||
	     other.isInstanceOf("com.shatteredpixel.shatteredpixeldungeon.levels."
	                        "rooms.standard.GrassyGraveRoom"))) {
		StandardRoom::merge(l, other, mergeRect, Terrain::GRASS);
	} else {
		StandardRoom::merge(l, other, mergeRect, mergeTerrain);
	}
}

// Java: @Override public void paint(Level level) (:64-119)
void PlantsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::GRASS);
	Painter::fill(level, *this, 2, Terrain::HIGH_GRASS);

	if (spd::Math::min(width(), height()) >= 7) {
		Painter::fill(level, *this, 3, Terrain::GRASS);
	}

	const Point center = this->center();

	// Place at least 2 plants for rooms with at least 9 in one dimension.
	if (spd::Math::max(width(), height()) >= 9) {
		// Place 4 plants for very large rooms.
		if (spd::Math::min(width(), height()) >= 11) {
			Painter::drawLine(level, Point(left + 2, center.y),
			                  Point(right - 2, center.y), Terrain::HIGH_GRASS);
			Painter::drawLine(level, Point(center.x, top + 2),
			                  Point(center.x, bottom - 2), Terrain::HIGH_GRASS);
			plantSeed(level,
			          level.pointToCell(Point(center.x - 1, center.y - 1)));
			plantSeed(level,
			          level.pointToCell(Point(center.x + 1, center.y - 1)));
			plantSeed(level,
			          level.pointToCell(Point(center.x - 1, center.y + 1)));
			plantSeed(level,
			          level.pointToCell(Point(center.x + 1, center.y + 1)));

			// Place 2 plants otherwise: left/right.
		} else if (width() > height() ||
		           (width() == height() && Random::Int(2) == 0)) {
			Painter::drawLine(level, Point(center.x, top + 2),
			                  Point(center.x, bottom - 2), Terrain::HIGH_GRASS);
			plantSeed(level,
			          level.pointToCell(Point(center.x - 1, center.y)));
			plantSeed(level,
			          level.pointToCell(Point(center.x + 1, center.y)));

			// Top/bottom.
		} else {
			Painter::drawLine(level, Point(left + 2, center.y),
			                  Point(right - 2, center.y), Terrain::HIGH_GRASS);
			plantSeed(level,
			          level.pointToCell(Point(center.x, center.y - 1)));
			plantSeed(level,
			          level.pointToCell(Point(center.x, center.y + 1)));
		}

		// Place just one plant for smaller sized rooms.
	} else {
		plantSeed(level, level.pointToCell(center));
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"PlantsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:122-124)
bool PlantsRoom::canPlaceItem(const Point& p, Level& l) const {
	return StandardRoom::canPlaceItem(p, l) &&
	       l.plants.get(l.pointToCell(p)) == nullptr;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:127-129)
bool PlantsRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StandardRoom::canPlaceCharacter(p, l) &&
	       l.plants.get(l.pointToCell(p)) == nullptr;
}

// Java's `instanceof PlantsRoom`.
bool PlantsRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* PlantsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPlantsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlantsRoom",
	PlantsRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
