// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StudyRoom
// (SPN v4.0.3). See StudyRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StudyRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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

using items::Generator;

using painters::Painter;

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
StudyRoom::StudyRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:35-37)
int StudyRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:40-42)
int StudyRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
// (:45-47)
std::array<float, 3> StudyRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: @Override public void paint(Level level) (:50-90)
void StudyRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::BOOKSHELF);
	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StudyRoom::paint(): connected room has no Door yet");
		}
		Painter::drawInside(level, *this, *entry.value, 2, Terrain::EMPTY_SP);
		entry.value->set(Door::Type::REGULAR);
	}

	// TODO in Java too: add support for giant size as well?
	if (sizeCat == &SizeCategory::LARGE) {
		const int pillarW = (width() - 7) / 2;
		const int pillarH = (height() - 7) / 2;

		Painter::fill(level, left + 3, top + 3, pillarW, 1, Terrain::BOOKSHELF);
		Painter::fill(level, left + 3, top + 3, 1, pillarH, Terrain::BOOKSHELF);

		Painter::fill(level, left + 3, bottom - 2 - 1, pillarW, 1,
		              Terrain::BOOKSHELF);
		Painter::fill(level, left + 3, bottom - 2 - pillarH, 1, pillarH,
		              Terrain::BOOKSHELF);

		Painter::fill(level, right - 2 - pillarW, top + 3, pillarW, 1,
		              Terrain::BOOKSHELF);
		Painter::fill(level, right - 2 - 1, top + 3, 1, pillarH,
		              Terrain::BOOKSHELF);

		Painter::fill(level, right - 2 - pillarW, bottom - 2 - 1, pillarW, 1,
		              Terrain::BOOKSHELF);
		Painter::fill(level, right - 2 - 1, bottom - 2 - pillarH, 1, pillarH,
		              Terrain::BOOKSHELF);
	}

	// Java: Point center = center(); -- a local cannot share the method's
	// name in C++, so it is centerPoint here.
	const Point centerPoint = center();
	Painter::set(level, centerPoint, Terrain::PEDESTAL);

	// Java: Item prize = (Random.Int(2) == 0) ? level.findPrizeItem() : null;
	spd::Ref<items::Item> prize;
	if (Random::Int(2) == 0) {
		prize = level.findPrizeItem();
	}

	const int cell = centerPoint.x + centerPoint.y * level.width();

	if (prize != nullptr) {
		level.drop(prize, cell);
	} else {
		// Java: Generator.random( Random.oneOf(
		//     Generator.Category.POTION, Generator.Category.SCROLL))
		Generator::Category categories[] = {Generator::Category::POTION,
		                                    Generator::Category::SCROLL};
		const Generator::Category category = Random::oneOf(categories, 2);
		level.drop(Generator::random(category), cell);
	}
}

const char* StudyRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredStudyRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StudyRoom",
	StudyRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
