// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CellBlockRoom
// (SPN v4.0.3). See CellBlockRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CellBlockRoom.h"

#include <optional>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/EmptyRoom.h"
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
CellBlockRoom::CellBlockRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{0, 3, 1}; }
// (:32-35)
std::array<float, 3> CellBlockRoom::sizeCatProbs() const {
	return {0.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:37-122)
void CellBlockRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 3, Terrain::WALL);

	EmptyRoom internal;
	internal.set(left + 3, top + 3, right - 3, bottom - 3);

	int rows = (internal.width() - 1) / 3;
	int cols = (internal.height() - 1) / 3;

	if (internal.height() == 11) cols--;
	if (internal.width() == 11) rows--;

	// Java int division; a zero divisor is Java's ArithmeticException.
	if (rows == 0 || cols == 0) {
		spd::throwJavaException(
			"ArithmeticException",
			"CellBlockRoom::paint(): empty cell grid (%d rows, %d cols)", rows,
			cols);
	}

	int w = (internal.width() - 2 - (rows - 1)) / rows;
	int h = (internal.height() - 2 - (cols - 1)) / cols;

	int Wspacing = (rows * w + (rows + 1)) == internal.width() ? 1 : 2;
	int Hspacing = (cols * h + (cols + 1)) == internal.height() ? 1 : 2;

	// Java's nullable Boolean: null is a third state, so std::optional.
	std::optional<bool> topBottomDoors =
		rows > cols || (rows == cols && Random::Int(2) == 0);

	if (rows == 1 || cols == 1) {
		topBottomDoors = !topBottomDoors.value();
	}

	if (rows == 1 && cols == 1) {
		topBottomDoors = std::nullopt;
	}

	int openRooms = rows * cols;
	if (openRooms == 9) openRooms--;
	// if we're an entrance or exit, one room must be open
	const bool guaranteeOpenRoom = isEntrance() || isExit();

	for (int x = 0; x < rows; x++) {
		for (int y = 0; y < cols; y++) {
			// no center room
			if (rows == 3 && cols == 3 && x == 1 && y == 1) continue;

			// Java names these `left`/`top`, shadowing the Room fields.
			const int cellLeft = internal.left + 1 + (x * (w + Wspacing));
			const int cellTop = internal.top + 1 + (y * (h + Hspacing));

			if (Random::Int(w * h) == 0 && (!guaranteeOpenRoom || openRooms > 1)) {
				Painter::fill(level, cellLeft, cellTop, w, h, Terrain::REGION_DECO);
				openRooms--;
			} else {
				Painter::fill(level, cellLeft, cellTop, w, h, Terrain::EMPTY_SP);
			}

			if (!topBottomDoors.has_value()) {
				switch (Random::Int(4)) {
				case 0:
					Painter::set(level, internal.left,
					             internal.top + internal.height() / 2, Terrain::DOOR);
					break;
				case 1:
					Painter::set(level, internal.left + internal.width() / 2,
					             internal.top, Terrain::DOOR);
					break;
				case 2:
					Painter::set(level, internal.right,
					             internal.top + internal.height() / 2, Terrain::DOOR);
					break;
				case 3:
					Painter::set(level, internal.left + internal.width() / 2,
					             internal.bottom, Terrain::DOOR);
					break;
				default:
					break;
				}
			} else if (topBottomDoors.value()) {
				if (y == 0) {
					Painter::set(level, cellLeft + w / 2, cellTop - 1, Terrain::DOOR);
				} else if (y == cols - 1) {
					Painter::set(level, cellLeft + w / 2 - 1, cellTop + h,
					             Terrain::DOOR);
				} else if (x == 0) {
					Painter::set(level, cellLeft - 1, cellTop + h / 2 - 1,
					             Terrain::DOOR);
				} else if (x == rows - 1) {
					Painter::set(level, cellLeft + w, cellTop + h / 2, Terrain::DOOR);
				}
			} else if (!topBottomDoors.value()) {
				if (x == 0) {
					Painter::set(level, cellLeft - 1, cellTop + h / 2 - 1,
					             Terrain::DOOR);
				} else if (x == rows - 1) {
					Painter::set(level, cellLeft + w, cellTop + h / 2, Terrain::DOOR);
				} else if (y == 0) {
					Painter::set(level, cellLeft + w / 2, cellTop - 1, Terrain::DOOR);
				} else if (y == cols - 1) {
					Painter::set(level, cellLeft + w / 2 - 1, cellTop + h,
					             Terrain::DOOR);
				}
			}
		}
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CellBlockRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

const char* CellBlockRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredCellBlockRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"CellBlockRoom",
	CellBlockRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
