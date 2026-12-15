// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// ThickPillarsGooRoom (SPN v4.0.3). See ThickPillarsGooRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThickPillarsGooRoom.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/PerimeterRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

using painters::Painter;
using rooms::connection::PerimeterRoom;

// Java: public void paint(Level level) (:40-65)
void ThickPillarsGooRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::WATER);

	// Java int arithmetic (positive here: the room is at least LARGE's 10x10).
	const int pillarW = (width() - 8) / 2;
	const int pillarH = (height() - 8) / 2;

	Painter::fill(level, left + 2, top + 2, pillarW + 1, pillarH + 1,
	              Terrain::WALL);
	Painter::fill(level, left + 2, bottom - 2 - pillarH, pillarW + 1,
	              pillarH + 1, Terrain::WALL);
	Painter::fill(level, right - 2 - pillarW, top + 2, pillarW + 1,
	              pillarH + 1, Terrain::WALL);
	Painter::fill(level, right - 2 - pillarW, bottom - 2 - pillarH, pillarW + 1,
	              pillarH + 1, Terrain::WALL);

	PerimeterRoom::fillPerimiterPaths(level, *this, Terrain::EMPTY_SP);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"ThickPillarsGooRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupGooNest(level);

	spd::Ref<actors::mobs::Goo> boss = spd::makeRef<actors::mobs::Goo>();
	boss->pos = level.pointToCell(center());
	level.mobs.add(boss);
}

const char* ThickPillarsGooRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "ThickPillarsGooRoom";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"ThickPillarsGooRoom",
	ThickPillarsGooRoom);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
