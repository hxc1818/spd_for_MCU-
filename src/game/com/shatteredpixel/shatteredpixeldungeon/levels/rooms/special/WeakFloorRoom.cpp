// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.WeakFloorRoom
// (SPN v4.0.3). See WeakFloorRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/WeakFloorRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

const char* const kHiddenWellName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$HiddenWell";
const char* const kWellIDName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$WellID";

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java array indexing is checked; C++ vector indexing is not.
int32_t& elementAt(std::vector<int32_t>& v, int index, const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= v.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, index,
		                        static_cast<int>(v.size()));
	}
	return v[static_cast<size_t>(index)];
}

}  // namespace

// Java: public void paint( Level level ) (:39-77)
void WeakFloorRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::CHASM);

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: door.set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "WeakFloorRoom::paint(): no entrance Door");
	}
	door->set(Door::Type::REGULAR);

	// Java: Point well = null; (the false flag is Java's null).
	Point well;
	bool hasWell = false;

	if (door->x == left) {
		for (int i = top + 1; i < bottom; i++) {
			Painter::drawInside(level, *this, Point(left, i),
			                    Random::IntRange(1, width() - 4),
			                    Terrain::EMPTY_SP);
		}
		const int wellY = Random::Int(2) == 0 ? top + 2 : bottom - 1;
		well.set(right - 1, wellY);
		hasWell = true;
	} else if (door->x == right) {
		for (int i = top + 1; i < bottom; i++) {
			Painter::drawInside(level, *this, Point(right, i),
			                    Random::IntRange(1, width() - 4),
			                    Terrain::EMPTY_SP);
		}
		const int wellY = Random::Int(2) == 0 ? top + 2 : bottom - 1;
		well.set(left + 1, wellY);
		hasWell = true;
	} else if (door->y == top) {
		for (int i = left + 1; i < right; i++) {
			Painter::drawInside(level, *this, Point(i, top),
			                    Random::IntRange(1, height() - 4),
			                    Terrain::EMPTY_SP);
		}
		const int wellX = Random::Int(2) == 0 ? left + 1 : right - 1;
		well.set(wellX, bottom - 1);
		hasWell = true;
	} else if (door->y == bottom) {
		for (int i = left + 1; i < right; i++) {
			Painter::drawInside(level, *this, Point(i, bottom),
			                    Random::IntRange(1, height() - 4),
			                    Terrain::EMPTY_SP);
		}
		const int wellX = Random::Int(2) == 0 ? left + 1 : right - 1;
		well.set(wellX, top + 2);
		hasWell = true;
	}

	if (!hasWell) {
		// Java: Painter.set(level, null, ...) -- an entrance is always on an
		// edge, so this is only the faithful NPE for a malformed Door.
		spd::throwJavaException("NullPointerException",
		                        "WeakFloorRoom::paint(): entrance is not on an edge");
	}
	Painter::set(level, well, Terrain::CHASM);
	spd::Ref<HiddenWell> vis = spd::makeRef<HiddenWell>();
	vis->pos(well.x, well.y);
	level.customTiles.add(vis);

	(void)actors::blobs::Blob::seed(well.x + level.width() * well.y, 1,
	                                spd::findClass(kWellIDName), level);
}

const char* WeakFloorRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool WeakFloorRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// HiddenWell (:79-103)
// ---------------------------------------------------------------------------

// Java's instance initializer (:81-84):
//   texture = Assets.Environment.WEAK_FLOOR; tileW = tileH = 1;
WeakFloorRoom::HiddenWell::HiddenWell() {
	// TODO(Assets): Assets.Environment.WEAK_FLOOR is not ported, so the
	// texture stays null (CustomTilemap::create() then asserts, faithfully).
	tileW = 1;
	tileH = 1;
}

const char* WeakFloorRoom::HiddenWell::javaClassName() const {
	return kHiddenWellName;
}

// Java: @Override public Tilemap create() (:87-91)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
WeakFloorRoom::HiddenWell::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture (see the
	// constructor); the call is kept so the refusal names the real site.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		tiles::CustomTilemap::create();
	// Java: v.map( new int[]{Dungeon.depth/5}, 1);
	if (v != nullptr) {
		v->map(std::vector<int>{Dungeon::depth / 5}, 1);
	}
	return v;
}

const messages::MessageClass*
WeakFloorRoom::HiddenWell::messageClass() const {
	static const messages::MessageClass kChain{kHiddenWellName, nullptr};
	return &kChain;
}

// Java: @Override public String name(int tileX, int tileY) (:93-96)
const char* WeakFloorRoom::HiddenWell::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: Messages.get(this, "name"). The String must outlive the call, so
	// the lookup is cached in a function-local static.
	static const spd::String kName =
		messages::Messages::get(messageClass(), "name");
	return kName.c_str();
}

// Java: @Override public String desc(int tileX, int tileY) (:98-101)
const char* WeakFloorRoom::HiddenWell::desc(int x, int y) {
	(void)x;
	(void)y;
	static const spd::String kDesc =
		messages::Messages::get(messageClass(), "desc");
	return kDesc.c_str();
}

// ---------------------------------------------------------------------------
// WellID (:106-128)
// ---------------------------------------------------------------------------

const char* WeakFloorRoom::WellID::javaClassName() const {
	return kWellIDName;
}

// Java: @Override public Notes.Landmark landmark() (:108-112)
const char* WeakFloorRoom::WellID::landmark() {
	// Java: return Notes.Landmark.DISTANT_WELL;
	// Notes.Landmark is unported: return the dotted enum constant name (the
	// Statue.cpp convention).
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark."
	       "DISTANT_WELL";
}

// Java: @Override protected void evolve() (:114-127)
void WeakFloorRoom::WellID::evolve() {
	int cell;
	Level& level = levelOrThrow("WellID::evolve");
	for (int i = area.top - 1; i <= area.bottom; i++) {
		for (int j = area.left - 1; j <= area.right; j++) {
			cell = j + i * level.width();
			if (level.insideMap(cell)) {
				elementAt(off, cell, "WellID::evolve") =
					elementAt(cur, cell, "WellID::evolve");
				volume += elementAt(off, cell, "WellID::evolve");
			}
		}
	}
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py). HiddenWell is a
// tilemap helper and is deliberately not registered (this wave's rule).
namespace {

const bool kRegisteredWeakFloorRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom",
	WeakFloorRoom);

const bool kRegisteredWellID = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$WellID",
	WeakFloorRoom::WellID);

const bool kRegisteredHiddenWell = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$HiddenWell",
	WeakFloorRoom::HiddenWell);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
