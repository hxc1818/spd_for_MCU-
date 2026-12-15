// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatuesRoom
// (SPN v4.0.3). See StatuesRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatuesRoom.h"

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

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
StatuesRoom::StatuesRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(7, super.minWidth()); }
// (:33-35)
int StatuesRoom::minWidth() const {
	return spd::Math::max(7, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:38-40)
int StatuesRoom::minHeight() const {
	return spd::Math::max(7, StandardRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{9, 3, 1}; }
// (:43-45)
std::array<float, 3> StatuesRoom::sizeCatProbs() const {
	return {9.0f, 3.0f, 1.0f};
}

// Java: @Override public void paint(Level level) (:48-109)
//
// The Carpet custom tile (a CustomTilemap visual) is not ported at this
// commit: each `carpet.overrideTile(...)` below is a pure visual overlay, so it
// is skipped and the map painting plus every Random draw stay exactly Java's.
void StatuesRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StatuesRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	const int rows = (width() + 1) / 6;
	const int cols = (height() + 1) / 6;

	const int w = (width() - 4 - (rows - 1)) / rows;
	const int h = (height() - 4 - (cols - 1)) / cols;

	const int wSpacing = rows % 2 == width() % 2 ? 2 : 1;
	const int hSpacing = cols % 2 == height() % 2 ? 2 : 1;

	for (int x = 0; x < rows; x++) {
		for (int y = 0; y < cols; y++) {
			// Java names these locals left/top, shadowing the Room fields; the
			// port renames them (the project bans shadowing) and keeps the
			// explicit this-> reads Java wrote.
			const int tileLeft = this->left + 2 + (x * (w + wSpacing));
			const int tileTop = this->top + 2 + (y * (h + hSpacing));

			Painter::fill(level, tileLeft, tileTop, w, h,
			              Terrain::CUSTOM_DECO_EMPTY);

			Painter::set(level, tileLeft, tileTop, Terrain::STATUE);
			Painter::set(level, tileLeft + w - 1, tileTop, Terrain::STATUE);
			Painter::set(level, tileLeft, tileTop + h - 1, Terrain::STATUE);
			Painter::set(level, tileLeft + w - 1, tileTop + h - 1,
			             Terrain::STATUE);

			// Java: Carpet carpet = new Carpet(); carpet.setRect(...);
			// carpet.overrideTile(0, 0, Carpet.CITY_STATUE_TL); ... and
			// level.customTiles.add(carpet). Carpet is unported: visual only.

			// place a flaming pedestal or entrance/exit in the center
			if ((w >= 5 && h >= 5) ||
			    ((isEntrance() || isExit()) && rows == 1 && cols == 1)) {
				int cx = tileLeft + w / 2;
				if (w % 2 == 0 && Random::Int(2) == 0) {
					cx--;
				}
				int cy = tileTop + h / 2;
				if (h % 2 == 0 && Random::Int(2) == 0) {
					cy--;
				}
				if (isEntrance() && rows == 1 && cols == 1) {
					Painter::set(level, cx, cy, Terrain::ENTRANCE);
					// carpet.overrideTile(level, cx, cy, Carpet.CITY_ENTRANCE);
				} else if (isExit() && rows == 1 && cols == 1) {
					Painter::set(level, cx, cy, Terrain::EXIT);
					// carpet.overrideTile(level, cx, cy, Carpet.SKIP);
				} else {
					Painter::set(level, cx, cy, Terrain::REGION_DECO);
					// carpet.overrideTile(level, cx, cy, Carpet.CITY_PEDESTAL);
				}
			}
		}
	}
}

const char* StatuesRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredStatuesRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatuesRoom",
	StatuesRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
