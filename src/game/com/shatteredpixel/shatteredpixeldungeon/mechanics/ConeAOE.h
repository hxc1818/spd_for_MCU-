// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.mechanics.ConeAOE (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/mechanics/
//   ConeAOE.java (116 lines)
//
// WHAT THIS IS: a cone made of several Ballisticas scanning in an arc. The
// constructor walks the cone's outer arc every 0.5 degrees, clamps each scan
// point into the level bounds, and casts one Ballistica from the core ray's
// source to every unique cell found (plus, for radius >= 4, a second ring one
// cell inside the arc so the cone has no holes). `cells` is the union of every
// ray's path past its source; `outerRays` keeps the rays that landed on the
// outer arc.
//
// REPRESENTATION
//   * Java's HashSet<Integer> / LinkedHashSet<Integer> -> spd::HashSet /
//     spd::LinkedHashSet<int32_t> (compat/java_map.h). The compat HashSet
//     iterates in INSERTION order, so the LinkedHashSet's order is preserved
//     exactly; for the plain HashSet Java's identity-hash order is not
//     reproducible, and the port's insertion order is deterministic instead
//     (the same documented deviation as Actor.h's HashSet note).
//   * The Java constructor keeps a REFERENCE to the caller's Ballistica
//     (`coreRay = core`). The C++ value type stores a copy; no caller mutates
//     the core ray afterwards, so the observable behaviour is the same.
//   * `rays`/`outerRays` hold Ballistica values (Java holds the same object in
//     both lists when a ray is outer; the C++ lists each hold a copy).
//
// Java's nullable Integer fields (Ballistica.sourcePos/collisionPos/
// collisionProperties) are std::optional in the port; unboxing an empty one is
// Java's NullPointerException and is refused loudly. Dungeon.level is
// dereferenced directly by Java and is required here for the same reason.

#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

class ConeAOE {
public:
	// Java: public Ballistica coreRay; (:36)
	Ballistica coreRay;

	// Java: public ArrayList<Ballistica> outerRays = new ArrayList<>(); (:38)
	spd::ArrayList<Ballistica> outerRays;
	// Java: public ArrayList<Ballistica> rays = new ArrayList<>(); (:39)
	spd::ArrayList<Ballistica> rays;
	// Java: public HashSet<Integer> cells = new HashSet<>(); (:40)
	spd::HashSet<int32_t> cells;

	// Java: public ConeAOE( Ballistica core, float degrees ) (:42-44)
	ConeAOE(Ballistica core, float degrees);

	// Java: public ConeAOE( Ballistica core, float maxDist, float degrees,
	//                        int ballisticaParams ) (:46-114)
	ConeAOE(Ballistica core, float maxDist, float degrees,
	        int ballisticaParams);
};

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
