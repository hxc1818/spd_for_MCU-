// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossExitRoom (SPN v4.0.3). See SewerBossExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossExitRoom.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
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

// Java: @Override public int minWidth() { return Math.max(super.minWidth(),8); }
// (:39-42)
int SewerBossExitRoom::minWidth() const {
	return spd::Math::max(ExitRoom::minWidth(), 8);
}

// Java: @Override public int minHeight() (:44-47)
int SewerBossExitRoom::minHeight() const {
	return spd::Math::max(ExitRoom::minHeight(), 8);
}

// Java: public void paint(Level level) (:49-77)
void SewerBossExitRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"SewerBossExitRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	const Point c = center();

	Painter::fill(level, c.x - 1, c.y - 1, 3, 2, Terrain::WALL);
	Painter::fill(level, c.x - 1, c.y + 1, 3, 1, Terrain::EMPTY_SP);

	const int exitCell = level.pointToCell(c);
	Painter::set(level, exitCell, Terrain::LOCKED_EXIT);
	// The local is named exitTransition: Java calls it `exit`, which would
	// shadow Level::exit() in the C++ member scope.
	spd::Ref<features::LevelTransition> exitTransition =
		spd::makeRef<features::LevelTransition>(
			level, exitCell,
			features::LevelTransition::Type::REGULAR_EXIT);
	exitTransition->top--;
	exitTransition->left--;
	exitTransition->right++;
	level.transitions.add(exitTransition);

	// unported: `CustomTilemap vis = new SewerExit(); vis.pos(c.x-1, c.y);
	// level.customTiles.add(vis);` and the SewerExitOverhang wall visual.
	// CustomTilemap and the noosa Tilemap/Image layer do not exist in C++, and
	// both nested classes are pure visuals (see the header note).
}

const char* SewerBossExitRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "SewerBossExitRoom";
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossExitRoom",
	SewerBossExitRoom);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
