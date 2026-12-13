// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Statistics
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Statistics.java
//
// WHAT THIS IS: the run-wide scoreboard. Every field is static in Java and
// every field is static here; there is no instance and the class is not
// Bundlable (Java never stores a Statistics object, it only calls the two
// static bundle hooks, so the class registry does not list it).
//
// REPRESENTATION DECISIONS, each observable through the save format:
//
//  * int[] bossScores/questScores -> std::vector<int32_t>, because Java
//    REBINDS the array reference on restore (`bossScores =
//    bundle.getIntArray(BOSS_SCORES)`, Statistics.java:243). A save written
//    with three entries restores a THREE-element array in Java; a fixed
//    std::array<int,5> would silently truncate instead. reset() rebinds to
//    `new int[5]`, which is a 5-element zero vector here.
//
//  * HashSet<Class> itemTypesDiscovered -> spd::HashSet<const spd::Class*>.
//    A Java `Class` object is the port's registry entry (spd::Class, see
//    compat/Bundle.h); entries are obtained from spd::findClass(), whose
//    pointers are stable, so pointer identity is exactly Java's Class
//    identity. This set is order-insensitive in the game logic, and the
//    save writes it through putClassArray() in insertion order -- see the
//    iteration-order note in compat/java_map.h, same policy as everywhere.
//
//  * SparseArray<Float> floorsExplored -> game SparseArray<float>. The
//    Float boxes are never null at the call sites (put always supplies a
//    value), so an unboxed float is exact.
//
//  * Save keys are copied VERBATIM from the Java, including the ones that
//    look like typos: "priranhas" (piranhasKilled, :133), "potionsCooked"
//    (itemsCrafted, :132) and "thrownAssists" (thrownAttacks, :152). They
//    are part of the save format; "fixing" any of them breaks old saves.
//
// SEAM: reset() reads GamesInProgress.randomizedClass (Statistics.java:117,
// GamesInProgress.java:45). GamesInProgress is not ported, so the value is
// injected through a function pointer, Random::setErrorHandler style; the
// default provider returns false, which is the Java field's initial value.
// GamesInProgress's port will install a provider that reads its own static.
//
// NOT PORTED: preview(GamesInProgress.Info, Bundle) is a FATAL stub -- see
// preview() below. GamesInProgress.Info is the unported dependency and its
// shape belongs to the GamesInProgress port, not to this one.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_map.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class Statistics {
public:
	// Java: public static int goldCollected; (:32) -- and every field below
	// keeps its Java name. Java's default for every one of these is 0/false,
	// which is also the C++ static initialiser, so a fresh process sees the
	// same state Java sees before the first reset().
	static int32_t goldCollected;
	static int32_t deepestFloor;
	static int32_t highestAscent;
	static int32_t enemiesSlain;
	static int32_t foodEaten;
	static int32_t itemsCrafted;
	static int32_t piranhasKilled;
	static int32_t hazardAssistedKills;
	static int32_t ankhsUsed;
	// Java: tracks every item type 'seen' this run (i.e. would be added to
	// catalogs) (:41-42)
	static spd::HashSet<const spd::Class*> itemTypesDiscovered;

	// These are used for score calculation (:44-45)
	static int32_t progressScore;
	static int32_t heldItemValue;
	static int32_t treasureScore;
	static spd::game::com::watabou::utils::SparseArray<float> floorsExplored;
	static int32_t exploreScore;
	static std::vector<int32_t> bossScores;   // Java: int[5], see header note
	static int32_t totalBossScore;
	static std::vector<int32_t> questScores;  // Java: int[5], see header note
	static int32_t totalQuestScore;
	static float winMultiplier;
	static float chalMultiplier;
	static int32_t totalScore;

	// used for hero unlock badges (:59-60)
	static int32_t upgradesUsed;
	static int32_t sneakAttacks;
	static int32_t thrownAttacks;

	static int32_t spawnersAlive;

	static float duration;

	static bool qualifiedForNoKilling;
	static bool completedWithNoKilling;
	static bool qualifiedForBossRemainsBadge;
	static bool qualifiedForBossChallengeBadge;
	static bool qualifiedForRandomVictoryBadge;

	static bool vaultInjureWarned;

	static bool amuletObtained;
	static bool gameWon;
	static bool ascended;

	// Java: public static void reset() (:80). NOTE the one field reset() does
	// NOT touch: completedWithNoKilling is never reset in Java (it is only
	// ever set on victory), and the port preserves that exactly.
	static void reset();

	// Java: public static void storeInBundle(Bundle) (:169)
	static void storeInBundle(spd::Bundle& bundle);

	// Java: public static void restoreFromBundle(Bundle) (:216)
	static void restoreFromBundle(spd::Bundle& bundle);

	// Java: public static void preview(GamesInProgress.Info, Bundle) (:271).
	//
	// FATAL STUB. The Java body is two reads into an Info struct:
	//     info.goldCollected = bundle.getInt(GOLD);
	//     info.maxDepth      = bundle.getInt(DEEPEST);
	// GamesInProgress.Info is not ported and inventing a stand-in struct
	// here would put that type's shape in the wrong file (the GamesInProgress
	// port owns it). Calling this aborts with a message naming the missing
	// dependency, mirroring the Actor::init() stub policy: a silent no-op
	// would look like a working preview.
	static void preview();

	// ----------------------------------------------------------------
	// SEAM: GamesInProgress.randomizedClass (:117). Function-pointer
	// injection, same style as Random::setErrorHandler: passing nullptr
	// restores the default (returns false, the Java field's initial value).
	// ----------------------------------------------------------------
	typedef bool (*RandomizedClassProvider)();
	static void setRandomizedClassProvider(RandomizedClassProvider provider);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
