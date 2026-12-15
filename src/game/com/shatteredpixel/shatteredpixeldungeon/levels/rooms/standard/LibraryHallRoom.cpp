// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.LibraryHallRoom
// (SPN v4.0.3). See LibraryHallRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryHallRoom.h"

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
LibraryHallRoom::LibraryHallRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:32-34)
int LibraryHallRoom::minWidth() const {
	return spd::Math::max(7, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:37-39)
int LibraryHallRoom::minHeight() const {
	return spd::Math::max(7, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
// (:42-47)
std::array<float, 3> LibraryHallRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: @Override public void paint(Level level) (:49-142)
void LibraryHallRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	// we decide which way to lay out the room based on a few factors:
	float topBottomBooks = 0;
	float leftRightBooks = 0;

	// primarily we decide based on whether it is taller or wider
	if (width() > height()) {
		topBottomBooks += static_cast<float>(width() - height());
	} else if (height() > width()) {
		leftRightBooks += static_cast<float>(height() - width());
	}

	// but if one dimension is odd and the other's even, favor the odd one
	if (width() % 2 == 0 && height() % 2 != 0) {
		topBottomBooks += 2;
	} else if (width() % 2 != 0 && height() % 2 == 0) {
		leftRightBooks += 2;
	}

	// lastly, if all else is equal, prefer to leave the sides with the most
	// doors open
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LibraryHallRoom::paint(): connected room has no Door yet");
		}
		if (entry.value->x == left || entry.value->x == right) {
			topBottomBooks += 0.1f;
		} else {
			leftRightBooks += 0.1f;
		}
	}

	// Java: topBottomBooks > leftRightBooks
	//     || (topBottomBooks == leftRightBooks && Random.Int(2) == 0)
	// The && is short-circuit: the draw only happens when the floats are equal.
	bool layingOutLeftToRight;
	if (topBottomBooks > leftRightBooks) {
		layingOutLeftToRight = true;
	} else if (topBottomBooks == leftRightBooks) {
		layingOutLeftToRight = Random::Int(2) == 0;
	} else {
		layingOutLeftToRight = false;
	}

	int majorDim = layingOutLeftToRight ? height() : width();
	int minorDim = layingOutLeftToRight ? width() : height();

	// if room is sufficiently small/big, place row of bookcases along edges
	if (majorDim >= 11 || majorDim < 9) {
		if (layingOutLeftToRight) {
			Painter::drawLine(level, Point(left + 1, top + 1),
			                  Point(right - 1, top + 1), Terrain::BOOKSHELF);
			Painter::drawLine(level, Point(left + 1, bottom - 1),
			                  Point(right - 1, bottom - 1), Terrain::BOOKSHELF);
		} else {
			Painter::drawLine(level, Point(left + 1, top + 1),
			                  Point(left + 1, bottom - 1), Terrain::BOOKSHELF);
			Painter::drawLine(level, Point(right - 1, top + 1),
			                  Point(right - 1, bottom - 1), Terrain::BOOKSHELF);
		}
	}

	// `this->` because a local named center would otherwise shadow center().
	Point center = this->center();

	// if room is sufficiently big, place rows inset as well
	int lengthInset = 2;
	if (majorDim >= 9) {
		if (minorDim >= 13) {
			lengthInset++;
		}

		if (layingOutLeftToRight) {
			Painter::drawLine(level, Point(left + lengthInset, center.y - 2),
			                  Point(right - lengthInset, center.y - 2),
			                  Terrain::BOOKSHELF);
			Painter::drawLine(level, Point(left + lengthInset, center.y + 2),
			                  Point(right - lengthInset, center.y + 2),
			                  Terrain::BOOKSHELF);
		} else {
			Painter::drawLine(level, Point(center.x - 2, top + lengthInset),
			                  Point(center.x - 2, bottom - lengthInset),
			                  Terrain::BOOKSHELF);
			Painter::drawLine(level, Point(center.x + 2, top + lengthInset),
			                  Point(center.x + 2, bottom - lengthInset),
			                  Terrain::BOOKSHELF);
		}
	}

	if (minorDim % 2 == 1 && minorDim < 9) {
		Painter::set(level, center, Terrain::REGION_DECO);
	} else {
		int pedestalInset = 2;
		if (minorDim >= 10) {
			pedestalInset++;
			if (minorDim >= 13) {
				pedestalInset++;
			}
		}
		if (layingOutLeftToRight) {
			Painter::set(level, left + pedestalInset, center.y,
			             Terrain::REGION_DECO);
			Painter::set(level, right - pedestalInset, center.y,
			             Terrain::REGION_DECO);
		} else {
			Painter::set(level, center.x, top + pedestalInset,
			             Terrain::REGION_DECO);
			Painter::set(level, center.x, bottom - pedestalInset,
			             Terrain::REGION_DECO);
		}
	}

	// ensure doors can still be accessed
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LibraryHallRoom::paint(): connected room has no Door yet");
		}
		Painter::drawInside(level, *this, *entry.value, 1, Terrain::EMPTY);
		entry.value->set(Door::Type::REGULAR);
	}
}

const char* LibraryHallRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"LibraryHallRoom",
	LibraryHallRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
