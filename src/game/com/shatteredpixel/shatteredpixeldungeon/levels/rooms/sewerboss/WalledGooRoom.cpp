// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.WalledGooRoom
// (SPN v4.0.3). See WalledGooRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/WalledGooRoom.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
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
namespace sewerboss {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

// Java: public void paint(Level level) (:40-73)
void WalledGooRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	// Java int arithmetic (positive here: the room is at least LARGE's 10x10).
	const int pillarW = (width() - 6) / 2;
	const int pillarH = (height() - 6) / 2;

	Painter::fill(level, left + 2, top + 2, pillarW, 1, Terrain::WALL);
	Painter::fill(level, left + 2, top + 2, 1, pillarH, Terrain::WALL);

	Painter::fill(level, left + 2, bottom - 2, pillarW, 1, Terrain::WALL);
	Painter::fill(level, left + 2, bottom - 1 - pillarH, 1, pillarH,
	              Terrain::WALL);

	Painter::fill(level, right - 1 - pillarW, top + 2, pillarW, 1,
	              Terrain::WALL);
	Painter::fill(level, right - 2, top + 2, 1, pillarH, Terrain::WALL);

	Painter::fill(level, right - 1 - pillarW, bottom - 2, pillarW, 1,
	              Terrain::WALL);
	Painter::fill(level, right - 2, bottom - 1 - pillarH, 1, pillarH,
	              Terrain::WALL);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"WalledGooRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	Painter::fill(level, left + width() / 2 - 1, top + height() / 2 - 2,
	              2 + width() % 2, 4 + height() % 2, Terrain::WATER);
	Painter::fill(level, left + width() / 2 - 2, top + height() / 2 - 1,
	              4 + width() % 2, 2 + height() % 2, Terrain::WATER);

	setupGooNest(level);

	spd::Ref<actors::mobs::Goo> boss = spd::makeRef<actors::mobs::Goo>();
	boss->pos = level.pointToCell(center());
	level.mobs.add(boss);
}

// Java: @Override public boolean canPlaceWater(Point p) (:75-78)
bool WalledGooRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

const char* WalledGooRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "WalledGooRoom";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"WalledGooRoom",
	WalledGooRoom);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
