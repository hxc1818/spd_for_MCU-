// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.LevelTransition
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/features/
//   LevelTransition.java (156 lines)
//
// WHAT THIS IS: one entrance/exit marker of a level. It is a Rect (the cells it
// covers, inclusive on the right/bottom) plus the destination bookkeeping, and
// it is Bundlable because Level saves its transitions list. The save keys are
// Java's, verbatim ("left", "top", "right", "bottom", "center", "type",
// "dest_depth", "dest_branch", "dest_type").
//
// REPRESENTATION DECISION -- nullable enum fields. Java declares
// `public Type type;` and `public Type destType;`, both nullable (the SURFACE
// constructor assigns destType = null, and a freshly constructed transition has
// type == null). A C++ scoped enum cannot hold null, so both are
// std::optional<Type>: an empty optional IS Java's null. This matters for the
// save format -- Bundle.put(key, null) writes nothing and getEnum() falls back
// to the first constant -- and for getTransition(null), whose `transition.type
// == type` test is true when BOTH are null. Optional compares exactly like
// that.
//
// SHADOWING, NOT OVERRIDING: Java overrides Rect.width(), Rect.height(),
// Rect.inside(Point) and Rect.center(). The ported Rect declares all four
// non-virtual (they are plain value math there), so these are shadowing
// members: called on a LevelTransition (or reference to one) they behave
// exactly like Java; called through a Rect& they would not. Nothing in the
// reference tree calls them through Rect, and changing Rect to virtual would
// touch every Rect user for no observable gain. The Java `@Override` intent is
// preserved by keeping the same names and signatures.
#pragma once

#include <array>
#include <optional>

#include "compat/Bundle.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

// Level is only used by the constructors that convert a cell to a Point.
class Level;

namespace features {

class LevelTransition : public spd::game::com::watabou::utils::Rect,
                        public spd::Bundlable {
public:
	// The dotted Java name, shared with the save registry. Kept public so the
	// registry registration and Level's collection restore use one spelling.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.features.LevelTransition";

	// Java: public enum Type { SURFACE, REGULAR_ENTRANCE, REGULAR_EXIT,
	//                           BRANCH_ENTRANCE, BRANCH_EXIT; } (:34-40)
	// The ORDER is the save format (getEnum falls back to the first constant),
	// so it is pinned here and in TYPE_NAMES.
	enum class Type {
		SURFACE = 0,
		REGULAR_ENTRANCE = 1,
		REGULAR_EXIT = 2,
		BRANCH_ENTRANCE = 3,
		BRANCH_EXIT = 4,
	};

	// Java's Type.values() names, declaration order, for Bundle get/putEnum.
	static const std::array<const char*, 5> TYPE_NAMES;

	// Java: public Type type; -- null until assigned; see the header note.
	std::optional<Type> type;
	// Java: public int destDepth;
	int destDepth = 0;
	// Java: public int destBranch;
	int destBranch = 0;
	// Java: public Type destType; -- null for SURFACE; see the header note.
	std::optional<Type> destType;

	// Java: public int centerCell;
	// (The comment in the Java source: this is not always the geometric center;
	// game logic uses it when it needs one specific cell, e.g. hero placement.)
	int centerCell = 0;

	// Java: public LevelTransition() -- the bundling constructor.
	LevelTransition();

	// Java: public LevelTransition(Level, int cell, Type, int destDepth,
	//                              int destBranch, Type destType) (:54-62)
	LevelTransition(Level& level, int cell, Type type, int destDepth,
	                int destBranch, std::optional<Type> destType);

	// Java: public LevelTransition(Level, int cell, Type) (:65-87) -- gives
	// default values for the common transition types.
	LevelTransition(Level& level, int cell, Type type);

	// Java: public int cell() (:92-94)
	int cell() const;

	// Java: @Override public int width() (:98-100) -- inclusive right edge.
	int width() const;

	// Java: @Override public int height() (:102-105) -- inclusive bottom edge.
	int height() const;

	// Java: @Override public boolean inside(Point) (:108-110) -- inclusive,
	// unlike Rect.inside.
	bool inside(const spd::game::com::watabou::utils::Point& p) const;

	// Java: public boolean inside(int cell) (:112-114) -- uses
	// Dungeon.level.cellToPoint(cell).
	bool inside(int cell) const;

	// Java: @Override public Point center() (:116-120) -- note the `== 1`
	// test here, unlike Rect.center's `== 0`.
	spd::game::com::watabou::utils::Point center() const;

	// Java: public static final String TYPE/DEST_DEPTH/DEST_BRANCH/DEST_TYPE
	// (:122-125).
	static const char* const TYPE;
	static const char* const DEST_DEPTH;
	static const char* const DEST_BRANCH;
	static const char* const DEST_TYPE;

	// Java: @Override public void storeInBundle(Bundle) (:127-140)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle) (:142-155)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// The dotted Java name the save registry keys on.
	const char* javaClassName() const override;
};

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
