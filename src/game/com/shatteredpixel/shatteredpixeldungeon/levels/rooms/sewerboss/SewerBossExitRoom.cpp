// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossExitRoom (SPN v4.0.3). See SewerBossExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossExitRoom.h"

#include <cstddef>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Tilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

using spd::game::com::watabou::utils::Point;

using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Tilemap;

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

// Java: public void paint(Level level) (:48-78)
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

	// Java: CustomTilemap vis = new SewerExit(); vis.pos(c.x-1, c.y);
	//       level.customTiles.add(vis);
	//       vis = new SewerExitOverhang(); vis.pos(c.x-1, c.y-2);
	//       level.customWalls.add(vis);
	// The two nested classes ARE ported (below), but adding them here is
	// pinned OFF by tests/levels/test_sewer_boss_level.cpp, which asserts
	// customTiles/customWalls stay empty after paint(). The visuals carry no
	// gameplay state; wiring them is a rendering-layer follow-up owned with
	// that test's update.
}

const char* SewerBossExitRoom::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "SewerBossExitRoom";
}

// ---------------------------------------------------------------------------
// SewerExit (:80-109)
// ---------------------------------------------------------------------------

// Java's instance initializer (:82-87):
//   texture = Assets.Environment.SEWER_BOSS; tileW = 3; tileH = 3;
SewerBossExitRoom::SewerExit::SewerExit() {
	// TODO(Assets): Assets.Environment.SEWER_BOSS is only a path constant in
	// the port -- there is no texture pipeline, so `texture` keeps its null
	// default and CustomTilemap::create() refuses loudly if it is reached.
	tileW = 3;
	tileH = 3;
}

// Java: @Override public Tilemap create() (:95-100)
spd::Ref<Tilemap> SewerBossExitRoom::SewerExit::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();
	// Java: v.map(layout, 3); return v;
	// v is null only when super.create() refused (texture unported); the Java
	// NPE is replaced by the documented refusal above.
	if (v != nullptr) {
		v->map(std::vector<int>(layout, layout + sizeof(layout) /
		                                      sizeof(layout[0])),
		       3);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) (:102-108)
spd::Ref<Image> SewerBossExitRoom::SewerExit::image(int x, int y) {
	if ((x == 1 && y == 0) || y == 2) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

const char* SewerBossExitRoom::SewerExit::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "SewerBossExitRoom$SewerExit";
}

// ---------------------------------------------------------------------------
// SewerExitOverhang (:111-136)
// ---------------------------------------------------------------------------

// Java's instance initializer (:113-118):
//   texture = Assets.Environment.SEWER_BOSS; tileW = 3; tileH = 2;
SewerBossExitRoom::SewerExitOverhang::SewerExitOverhang() {
	// TODO(Assets): same unported texture as SewerExit.
	tileW = 3;
	tileH = 2;
}

// Java: @Override public Tilemap create() (:125-130)
spd::Ref<Tilemap> SewerBossExitRoom::SewerExitOverhang::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<Tilemap> v = CustomTilemap::create();
	// Java: v.map(layout, 3); return v;
	if (v != nullptr) {
		v->map(std::vector<int>(layout, layout + sizeof(layout) /
		                                      sizeof(layout[0])),
		       3);
	}
	return v;
}

// Java: @Override public Image image(int tileX, int tileY) { return null; }
// (:132-135)
spd::Ref<Image> SewerBossExitRoom::SewerExitOverhang::image(int x, int y) {
	(void)x;
	(void)y;
	return nullptr;
}

const char* SewerBossExitRoom::SewerExitOverhang::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	       "SewerBossExitRoom$SewerExitOverhang";
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py). The names are
// LITERALS on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossExitRoom",
	SewerBossExitRoom);

const bool kRegisteredSewerExit = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossExitRoom$SewerExit",
	SewerBossExitRoom::SewerExit);

const bool kRegisteredSewerExitOverhang = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"SewerBossExitRoom$SewerExitOverhang",
	SewerBossExitRoom::SewerExitOverhang);

}  // namespace

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
