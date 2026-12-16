// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// StatuesEntranceRoom (SPN v4.0.3). See StatuesEntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/StatuesEntranceRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

// Java's virtual initialiser draws once with {3,1,0}; see the header.
StatuesEntranceRoom::StatuesEntranceRoom()
	: StatuesRoom(StatuesRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
std::array<float, 3> StatuesEntranceRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean isEntrance() { return true; }
bool StatuesEntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public void paint(Level level)
void StatuesEntranceRoom::paint(Level& level) {
	StatuesRoom::paint(level);

	int entrance = -1;
	if (width() >= 11 || height() >= 11) {
		Point c = center();
		entrance = level.pointToCell(c);

		spd::Ref<tiles::custom::Carpet> carpet =
			spd::makeRef<tiles::custom::Carpet>();
		Rect carpetRect(c.x - 1, c.y - 1, c.x + 1, c.y + 1);
		if (width() % 2 == 0) {
			if (c.x < (left + right) / 2.0f) {
				carpetRect.right++;
			} else {
				carpetRect.left--;
			}
		}
		if (height() % 2 == 0) {
			if (c.y < (top + bottom) / 2.0f) {
				carpetRect.bottom++;
			} else {
				carpetRect.top--;
			}
		}

		for (const auto& p : carpetRect.getPoints()) {
			if (level.map[static_cast<size_t>(level.pointToCell(p))] !=
			    Terrain::STATUE) {
				Painter::set(level, p, Terrain::EMPTY_DECO);
			}
		}

		carpet->setRect(carpetRect.left, carpetRect.top,
		                carpetRect.width() + 1, carpetRect.height() + 1);
		carpet->overrideTile(entrance, level,
		                     tiles::custom::Carpet::CITY_ENTRANCE);
		// so other carpets are on top of it
		level.customTiles.add(0, carpet);
	} else {
		// already have an entrance placed in this case
		for (const auto& p : getPoints()) {
			if (level.map[static_cast<size_t>(level.pointToCell(p))] ==
			    Terrain::ENTRANCE) {
				entrance = level.pointToCell(p);
				break;
			}
		}
	}

	Painter::set(level, entrance, Terrain::ENTRANCE);
	level.transitions.add(spd::makeRef<features::LevelTransition>(
		level, entrance, features::LevelTransition::Type::REGULAR_ENTRANCE));
}

const char* StatuesEntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredStatuesEntranceRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.StatuesEntranceRoom",
	StatuesEntranceRoom);

}  // namespace

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
