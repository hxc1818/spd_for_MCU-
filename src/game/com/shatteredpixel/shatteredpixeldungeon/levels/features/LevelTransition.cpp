// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.LevelTransition
// (SPN v4.0.3). See LevelTransition.h for the nullable-enum representation and
// the Rect-shadowing note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

using spd::game::com::watabou::utils::Point;

const char* const LevelTransition::TYPE = "type";
const char* const LevelTransition::DEST_DEPTH = "dest_depth";
const char* const LevelTransition::DEST_BRANCH = "dest_branch";
const char* const LevelTransition::DEST_TYPE = "dest_type";

const std::array<const char*, 5> LevelTransition::TYPE_NAMES = {
	"SURFACE", "REGULAR_ENTRANCE", "REGULAR_EXIT", "BRANCH_ENTRANCE",
	"BRANCH_EXIT"};

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB. Same local helpers as
// Point.h/Rect.h, kept file-local here.
int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t javaSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}

}  // namespace

// Java: public LevelTransition() { super(); } (:50-52)
LevelTransition::LevelTransition() : spd::game::com::watabou::utils::Rect() {}

// Java: :54-62. The assignment order is Java's own; `set` does not touch the
// destination fields, so keeping the body verbatim is both faithful and
// readable.
LevelTransition::LevelTransition(Level& level, int cell, Type t, int dd,
                                 int db, std::optional<Type> dt) {
	centerCell = cell;
	const Point p = level.cellToPoint(cell);
	set(p.x, p.y, p.x, p.y);
	type = t;
	destDepth = dd;
	destBranch = db;
	destType = dt;
}

// Java: :65-87 -- default destinations for the common transition types.
LevelTransition::LevelTransition(Level& level, int cell, Type t) {
	centerCell = cell;
	const Point p = level.cellToPoint(cell);
	set(p.x, p.y, p.x, p.y);
	type = t;
	switch (t) {
	case Type::REGULAR_ENTRANCE:
	default:
		destDepth = Dungeon::depth - 1;
		destBranch = Dungeon::branch;
		destType = Type::REGULAR_EXIT;
		break;
	case Type::REGULAR_EXIT:
		destDepth = Dungeon::depth + 1;
		destBranch = Dungeon::branch;
		destType = Type::REGULAR_ENTRANCE;
		break;
	case Type::SURFACE:
		destDepth = 0;
		destBranch = 0;
		destType = std::nullopt;
		break;
	}
}

// Java: public int cell() (:92-94)
int LevelTransition::cell() const {
	return centerCell;
}

// Java: @Override public int width() { return super.width()+1; } (:98-100)
int LevelTransition::width() const {
	return javaAdd(spd::game::com::watabou::utils::Rect::width(), 1);
}

// Java: @Override public int height() { return super.height()+1; } (:102-105)
int LevelTransition::height() const {
	return javaAdd(spd::game::com::watabou::utils::Rect::height(), 1);
}

// Java: @Override public boolean inside(Point p) (:108-110) -- INCLUSIVE,
// unlike Rect.inside ([left,right) x [top,bottom)).
bool LevelTransition::inside(const Point& p) const {
	return p.x >= left && p.x <= right && p.y >= top && p.y <= bottom;
}

// Java: public boolean inside(int cell) (:112-114)
bool LevelTransition::inside(int cell) const {
	// Java: Dungeon.level.cellToPoint(cell); a null level is an NPE there.
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "LevelTransition::inside(): Dungeon.level is null");
	}
	return inside(Dungeon::level->cellToPoint(cell));
}

// Java: @Override public Point center() (:116-120)
//
// NOTE the `% 2 == 1` test -- Rect.center() uses `% 2 == 0`. The argument
// order matters too: Java evaluates the x argument (and its Random.Int) before
// the y one, so the draws happen x then y.
Point LevelTransition::center() const {
	const int32_t dx = javaSub(right, left);
	const int32_t dy = javaSub(bottom, top);

	int32_t x = javaAdd(left, right) / 2;
	if (dx % 2 == 1) {
		x = javaAdd(x, spd::game::com::watabou::utils::Random::Int(2));
	}
	int32_t y = javaAdd(top, bottom) / 2;
	if (dy % 2 == 1) {
		y = javaAdd(y, spd::game::com::watabou::utils::Random::Int(2));
	}
	return Point(x, y);
}

// Java: @Override public void storeInBundle(Bundle) (:127-140)
void LevelTransition::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt("left", left);
	bundle.putInt("top", top);
	bundle.putInt("right", right);
	bundle.putInt("bottom", bottom);

	bundle.putInt("center", centerCell);

	// Java's Bundle.put(key, Enum) writes value.name(), or nothing for null.
	bundle.putEnum(TYPE,
	               type ? TYPE_NAMES[static_cast<size_t>(*type)] : nullptr);
	bundle.putInt(DEST_DEPTH, destDepth);
	bundle.putInt(DEST_BRANCH, destBranch);
	bundle.putEnum(DEST_TYPE,
	               destType ? TYPE_NAMES[static_cast<size_t>(*destType)]
	                        : nullptr);
}

// Java: @Override public void restoreFromBundle(Bundle) (:142-155)
void LevelTransition::restoreFromBundle(spd::Bundle& bundle) {
	left = bundle.getInt("left");
	top = bundle.getInt("top");
	right = bundle.getInt("right");
	bottom = bundle.getInt("bottom");

	centerCell = bundle.getInt("center");

	// Java: type = bundle.getEnum(TYPE, Type.class) -- ALWAYS assigns, and a
	// missing/unknown name falls back to the first constant (SURFACE).
	type = static_cast<Type>(
		bundle.getEnum(TYPE, TYPE_NAMES.data(), static_cast<int>(TYPE_NAMES.size())));
	destDepth = bundle.getInt(DEST_DEPTH);
	destBranch = bundle.getInt(DEST_BRANCH);
	// Java: if (bundle.contains(DEST_TYPE)) destType = ... -- absent stays null.
	if (bundle.contains(DEST_TYPE)) {
		destType = static_cast<Type>(bundle.getEnum(
			DEST_TYPE, TYPE_NAMES.data(), static_cast<int>(TYPE_NAMES.size())));
	}
}

const char* LevelTransition::javaClassName() const {
	return JAVA_CLASS_NAME;
}

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). A save holding a
// transition therefore restores the real class.
//
// The name is spelled as a LITERAL on purpose: the generator scans C++ for
// string-literal registrations, so a LevelTransition::JAVA_CLASS_NAME constant
// would be invisible to it. test_level_bundle.cpp pins that the literal, the
// constant and javaClassName() agree.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.LevelTransition",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::features::
		LevelTransition);

}  // namespace
