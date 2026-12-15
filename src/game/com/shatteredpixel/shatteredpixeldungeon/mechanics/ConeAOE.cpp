// SPD-MCU -- port of ...mechanics.ConeAOE (SPN v4.0.3), implementation.
// ConeAOE.h owns the scope and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

namespace {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;

// Java dereferences Dungeon.level directly (cellToPoint/pointToCell/width/...):
// a null level is its NullPointerException.
levels::Level& levelOrThrow() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "ConeAOE: Dungeon.level is null");
	}
	return *Dungeon::level;
}

// Java unboxes a nullable Integer (sourcePos/collisionPos/collisionProperties)
// at its use sites; a null is a NullPointerException.
int32_t unbox(const std::optional<int32_t>& value, const char* what) {
	if (!value.has_value()) {
		spd::throwJavaException("NullPointerException", "ConeAOE: %s is null",
		                        what);
	}
	return *value;
}

// Java's `(int)Math.floor(v)`: floor in double (the float widens exactly),
// then the JVM's saturating double -> int narrowing (NaN -> 0).
int32_t floorToInt(float v) {
	const double d = std::floor(static_cast<double>(v));
	if (d != d) return 0;  // NaN
	if (d >= 2147483647.0) return INT32_MAX;
	if (d <= -2147483648.0) return INT32_MIN;
	return static_cast<int32_t>(d);
}

// Java: (int)GameMath.gate(0, (int)Math.floor(v), max). gate is float in Java
// (the int operands widen), and the outer cast narrows back to int.
int32_t gateCoord(float v, int32_t max) {
	return static_cast<int32_t>(GameMath::gate(
		0.0f, static_cast<float>(floorToInt(v)), static_cast<float>(max)));
}

}  // namespace

// Java: public ConeAOE( Ballistica core, float degrees ) (:42-44)
//   this( core, Float.POSITIVE_INFINITY, degrees, core.collisionProperties );
ConeAOE::ConeAOE(Ballistica core, float degrees)
    : ConeAOE(core, std::numeric_limits<float>::infinity(), degrees,
              unbox(core.collisionProperties, "core.collisionProperties")) {}

// Java: public ConeAOE( Ballistica core, float maxDist, float degrees,
//                        int ballisticaParams ) (:46-114)
ConeAOE::ConeAOE(Ballistica core, float maxDist, float degrees,
                 int ballisticaParams)
    : coreRay(core) {

	levels::Level& level = levelOrThrow();

	const int32_t fromPos = unbox(core.sourcePos, "core.sourcePos");
	const int32_t toPos = unbox(core.collisionPos, "core.collisionPos");

	// Java: PointF fromP = new PointF(Dungeon.level.cellToPoint(core.sourcePos));
	//         fromP.x += 0.5f; fromP.y += 0.5f; (:52-54)
	PointF fromP(level.cellToPoint(fromPos));
	fromP.x += 0.5f;
	fromP.y += 0.5f;

	// Java: PointF toP = new PointF(Dungeon.level.cellToPoint(core.collisionPos));
	//         toP.x += 0.5f; toP.y += 0.5f; (:56-58)
	PointF toP(level.cellToPoint(toPos));
	toP.x += 0.5f;
	toP.y += 0.5f;

	// Java: if (PointF.distance(fromP, toP) > maxDist)
	//             toP = PointF.inter(fromP, toP,
	//                                maxDist/PointF.distance(fromP, toP)); (:61-63)
	if (PointF::distance(fromP, toP) > maxDist) {
		toP = PointF::inter(fromP, toP,
		                    maxDist / PointF::distance(fromP, toP));
	}

	// Java: float circleRadius = PointF.distance(fromP, toP);
	//         circleRadius += 0.5f; (:67-68)
	float circleRadius = PointF::distance(fromP, toP);
	circleRadius += 0.5f;

	// Java: PointF scan = new PointF(); Point scanInt = new Point(); (:71-72)
	PointF scan;
	Point scanInt;

	// Java: float initalAngle = PointF.angle(fromP, toP)/PointF.G2R; (:73)
	// (Java's own spelling of the local is "inital"; kept for a readable diff.)
	const float initalAngle = PointF::angle(fromP, toP) / PointF::G2R;

	// Java: LinkedHashSet<Integer> targetCells = new LinkedHashSet<>();
	//         LinkedHashSet<Integer> outerCells = new LinkedHashSet<>(); (:75-76)
	spd::LinkedHashSet<int32_t> targetCells;
	spd::LinkedHashSet<int32_t> outerCells;

	// Java: for (float a = initalAngle+degrees/2f;
	//              a >= initalAngle-degrees/2f; a -= 0.5f) { (:79)
	for (float a = initalAngle + degrees / 2.0f;
	     a >= initalAngle - degrees / 2.0f; a -= 0.5f) {

		// Java (:80-83)
		scan.polar(a * PointF::G2R, circleRadius);
		scan.offset(fromP);
		scan.x += (fromP.x > scan.x ? +0.5f : -0.5f);
		scan.y += (fromP.y > scan.y ? +0.5f : -0.5f);

		// Java (:84-86)
		scanInt.set(gateCoord(scan.x, level.width() - 1),
		            gateCoord(scan.y, level.height() - 1));
		{
			const int32_t cell = level.pointToCell(scanInt);
			targetCells.add(cell);
			outerCells.add(cell);
		}

		// Java: if the cone is large enough, also cast rays to cells just
		// inside of the outer arc -- this helps fill in any holes when
		// casting rays (:91-100).
		if (circleRadius >= 4.0f) {
			scan.polar(a * PointF::G2R, circleRadius - 1.0f);
			scan.offset(fromP);
			scan.x += (fromP.x > scan.x ? +0.5f : -0.5f);
			scan.y += (fromP.y > scan.y ? +0.5f : -0.5f);

			scanInt.set(gateCoord(scan.x, level.width() - 1),
			            gateCoord(scan.y, level.height() - 1));
			targetCells.add(level.pointToCell(scanInt));
		}
	}

	// Java: for (int c : targetCells) { (:105)
	for (const int32_t c : targetCells) {
		// Java: Ballistica ray = new Ballistica(core.sourcePos, c,
		//                                       ballisticaParams); (:106)
		const Ballistica ray(fromPos, c, ballisticaParams);
		// Java: cells.addAll(ray.subPath(1, ray.dist)); (:107)
		for (const int32_t cell : ray.subPath(1, ray.dist)) {
			cells.add(cell);
		}
		// Java: rays.add(ray); (:108)
		rays.add(ray);
		// Java: if (outerCells.contains(c)) outerRays.add(ray); (:109-111)
		if (outerCells.contains(c)) {
			outerRays.add(ray);
		}
	}
}

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
