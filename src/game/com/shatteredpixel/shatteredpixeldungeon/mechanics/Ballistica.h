// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/mechanics/
//   Ballistica.java (172 lines)
//
// WHAT THIS IS: the Bresenham trajectory every ranged attack and wand casts.
// It walks the cells from `from` towards `to`, records the FULL path (Java's
// comment: including the tiles after collision -- use subPath() for the common
// "source to collision" slice) and the first cell the projectile collides
// with. `dist` is that collision's index into `path`.
//
// Collision rules, exactly as Java (:115-151):
//   * solid terrain with no char there -> collide with the PREVIOUS cell (so a
//     bolt does not stop short of a closed door; Java deliberately does not
//     test [solid] here);
//   * solid terrain -> collide with the cell itself, except a soft-solid
//     (passable or avoid) cell when IGNORE_SOFT_SOLID is set;
//   * a char (Actor.findChar) -> collide, unless it is the source cell;
//   * the target cell -> collide when STOP_TARGET is set.
// Every rule only records the FIRST collision (collide(), :154-159).
//
// REPRESENTATION
//   * Java's nullable Integer fields (sourcePos, collisionPos,
//     collisionProperties) -> std::optional<int32_t>; an empty optional is
//     Java's null. `dist` is declared Integer in Java but is always an int, so
//     it stays int32_t.
//   * ArrayList<Integer> / List<Integer> -> spd::ArrayList<int32_t>.
//   * subPath()'s `try/catch (Exception)` -> an explicit range check. The catch
//     returns an empty list (its only observable result); Java's
//     ShatteredPixelDungeon.reportException() is not ported, so the port logs
//     the diagnostic through spd::javaLog instead. The compat subList() is
//     never reached out of range.
//
// FRIENDLY_MAGIC is NOT a constant of SPN v4.0.3's Ballistica (it exists in
// other SPD versions). It is deliberately not invented here: the constants
// below are Java's (:42-51) verbatim, with the names, values and types the
// existing callers already use.
//
// RUNTIME DEPENDENCY: build() reads Dungeon.level (width, insideMap,
// passable/avoid/solid) and Actor.findChar(); both are ported, so the class is
// fully usable. A missing Dungeon.level is Java's NullPointerException and is
// refused loudly.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/java_list.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

class Ballistica {
public:
	// Java (:42-45): parameters to specify the colliding cell.
	static constexpr int32_t STOP_TARGET = 1;
	static constexpr int32_t STOP_CHARS = 2;
	static constexpr int32_t STOP_SOLID = 4;
	static constexpr int32_t IGNORE_SOFT_SOLID = 8;

	// Java (:47-51).
	static constexpr int32_t PROJECTILE = STOP_TARGET | STOP_CHARS | STOP_SOLID;
	static constexpr int32_t MAGIC_BOLT = STOP_CHARS | STOP_SOLID;
	static constexpr int32_t WONT_STOP = 0;

	// Java: public ArrayList<Integer> path = new ArrayList<>(); (:35)
	spd::ArrayList<int32_t> path;
	// Java: public Integer sourcePos = null; (:36)
	std::optional<int32_t> sourcePos;
	// Java: public Integer collisionPos = null; (:37)
	std::optional<int32_t> collisionPos;
	// Java: public Integer collisionProperties = null; (:38)
	std::optional<int32_t> collisionProperties;
	// Java: public Integer dist = 0; (:39)
	int32_t dist = 0;

	// Java: public Ballistica(int from, int to, int params) (:54-72)
	Ballistica(int from, int to, int params);

	// Java: public List<Integer> subPath(int start, int end) (:163-171) --
	// returns a segment of the path from start to end, inclusive (end is
	// clamped to the last index). An out-of-range request returns an empty
	// list, exactly like Java's catch block.
	//
	// DIVERGENCE (compat, documented): Java's subList() is a VIEW backed by
	// path; spd::ArrayList::subList() returns a COPY. No ported caller mutates
	// the result, so the observable behaviour is the same.
	spd::ArrayList<int32_t> subPath(int start, int end) const;

private:
	// Java: private void build(int from, int to, boolean stopTarget,
	//     boolean stopChars, boolean stopTerrain, boolean ignoreSoftSolid)
	//     (:74-152)
	void build(int from, int to, bool stopTarget, bool stopChars,
	           bool stopTerrain, bool ignoreSoftSolid);

	// Java: private void collide(int cell) (:154-159) -- record only the
	// first collision.
	void collide(int cell);
};

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
