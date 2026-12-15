// SPD-MCU -- port of ...mechanics.Ballistica. See Ballistica.h for the scope,
// the collision rules and the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

#include <algorithm>
#include <cstdlib>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;

namespace {

// Java reads Dungeon.level (a field access, so a null level is a
// NullPointerException at the first use). There is no exception unwinding in
// this build, so refuse loudly with Java's exception name.
void requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Ballistica: Dungeon.level is null");
	}
}

}  // namespace

// Java (:54-72).
Ballistica::Ballistica(int from, int to, int params) {
	sourcePos = from;
	collisionProperties = params;
	build(from, to,
	      (params & STOP_TARGET) > 0,
	      (params & STOP_CHARS) > 0,
	      (params & STOP_SOLID) > 0,
	      (params & IGNORE_SOFT_SOLID) > 0);

	if (collisionPos.has_value()) {
		dist = path.indexOf(*collisionPos);
	} else if (!path.isEmpty()) {
		dist = path.size() - 1;
		collisionPos = path.get(dist);
	} else {
		path.add(from);
		collisionPos = from;
		dist = 0;
	}
}

// Java (:74-152). The Bresenham walk is verbatim; do not "simplify" the
// stepA/stepB swap or the err arithmetic.
void Ballistica::build(int from, int to, bool stopTarget, bool stopChars,
                       bool stopTerrain, bool ignoreSoftSolid) {
	requireLevel();
	const auto& level = *Dungeon::level;

	const int w = level.width();
	if (w == 0) {
		// Java: `from % w` (and `from / w`) throw ArithmeticException.
		spd::throwJavaException(
			"ArithmeticException",
			"Ballistica::build(): Dungeon.level.width() is 0");
	}

	const int x0 = from % w;
	const int x1 = to % w;
	const int y0 = from / w;
	const int y1 = to / w;

	int dx = x1 - x0;
	int dy = y1 - y0;

	const int stepX = dx > 0 ? +1 : -1;
	const int stepY = dy > 0 ? +1 : -1;

	dx = std::abs(dx);
	dy = std::abs(dy);

	int stepA;
	int stepB;
	int dA;
	int dB;

	if (dx > dy) {
		stepA = stepX;
		stepB = stepY * w;
		dA = dx;
		dB = dy;
	} else {
		stepA = stepY * w;
		stepB = stepX;
		dA = dy;
		dB = dx;
	}

	// sourcePos is always `from` here (the constructor assigns it before
	// build), but Java compares against the nullable Integer, so keep the
	// unboxed value explicit instead of dereferencing an optional.
	const int source = sourcePos.value_or(from);

	int cell = from;

	int err = dA / 2;
	while (level.insideMap(cell)) {

		// if we're in solid terrain, and there's no char there, collide with
		// the previous cell. we don't use solid here because we don't want to
		// stop short of closed doors.
		if (!collisionPos.has_value() && stopTerrain && cell != source &&
		    !level.passable[cell] && !level.avoid[cell] &&
		    Actor::findChar(cell) == nullptr) {
			collide(path.get(path.size() - 1));
		}

		path.add(cell);

		if (!collisionPos.has_value() && stopTerrain && cell != source &&
		    level.solid[cell]) {
			if (ignoreSoftSolid &&
			    (level.passable[cell] || level.avoid[cell])) {
				// do nothing
			} else {
				collide(cell);
			}
		}
		if (!collisionPos.has_value() && cell != source && stopChars &&
		    Actor::findChar(cell) != nullptr) {
			collide(cell);
		}
		if (!collisionPos.has_value() && cell == to && stopTarget) {
			collide(cell);
		}

		cell += stepA;

		err += dB;
		if (err >= dA) {
			err = err - dA;
			cell = cell + stepB;
		}
	}
}

// Java (:154-159): we only want to record the first position collision
// occurs at.
void Ballistica::collide(int cell) {
	if (!collisionPos.has_value()) {
		collisionPos = cell;
	}
}

// Java (:163-171). The try/catch is reproduced as an explicit range check:
// Java catches anything subList throws, reports it and returns an empty list.
// The reporting is ShatteredPixelDungeon.reportException() (unported UI/crash
// plumbing), replaced by spd::javaLog; the returned value is identical.
spd::ArrayList<int32_t> Ballistica::subPath(int start, int end) const {
	end = std::min(end, path.size() - 1);
	const int to = end + 1;
	if (start < 0 || to > path.size() || start > to) {
		spd::javaLog(
			"Ballistica::subPath(%d, %d): out of range for a path of %d",
			start, end, path.size());
		return spd::ArrayList<int32_t>();
	}
	return path.subList(start, to);
}

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
