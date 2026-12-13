// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Statistics
// (SPN v4.0.3). See Statistics.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"

#include <string>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// ---------------------------------------------------------------------------
// Statics. Java initialises every field to its zero value at class load;
// the C++ definitions below do the same, including the two `new int[5]`
// arrays (zero-filled 5-element vectors).
// ---------------------------------------------------------------------------

int32_t Statistics::goldCollected = 0;
int32_t Statistics::deepestFloor = 0;
int32_t Statistics::highestAscent = 0;
int32_t Statistics::enemiesSlain = 0;
int32_t Statistics::foodEaten = 0;
int32_t Statistics::itemsCrafted = 0;
int32_t Statistics::piranhasKilled = 0;
int32_t Statistics::hazardAssistedKills = 0;
int32_t Statistics::ankhsUsed = 0;
spd::HashSet<const spd::Class*> Statistics::itemTypesDiscovered;

int32_t Statistics::progressScore = 0;
int32_t Statistics::heldItemValue = 0;
int32_t Statistics::treasureScore = 0;
spd::game::com::watabou::utils::SparseArray<float> Statistics::floorsExplored;
int32_t Statistics::exploreScore = 0;
std::vector<int32_t> Statistics::bossScores(5, 0);
int32_t Statistics::totalBossScore = 0;
std::vector<int32_t> Statistics::questScores(5, 0);
int32_t Statistics::totalQuestScore = 0;
// Java: plain `public static float winMultiplier;` -- 0f until reset()
// assigns 1. Deliberately 0 here, not 1: a fresh process must match Java
// before the first reset() call.
float Statistics::winMultiplier = 0.0f;
float Statistics::chalMultiplier = 0.0f;
int32_t Statistics::totalScore = 0;

int32_t Statistics::upgradesUsed = 0;
int32_t Statistics::sneakAttacks = 0;
int32_t Statistics::thrownAttacks = 0;

int32_t Statistics::spawnersAlive = 0;

float Statistics::duration = 0.0f;

bool Statistics::qualifiedForNoKilling = false;
bool Statistics::completedWithNoKilling = false;
bool Statistics::qualifiedForBossRemainsBadge = false;
bool Statistics::qualifiedForBossChallengeBadge = false;
bool Statistics::qualifiedForRandomVictoryBadge = false;

bool Statistics::vaultInjureWarned = false;

bool Statistics::amuletObtained = false;
bool Statistics::gameWon = false;
bool Statistics::ascended = false;

// ---------------------------------------------------------------------------
// SEAM: GamesInProgress.randomizedClass (GamesInProgress.java:45).
// ---------------------------------------------------------------------------

namespace {

bool defaultRandomizedClassProvider() {
	// Java: `public static boolean randomizedClass = false;`
	return false;
}

Statistics::RandomizedClassProvider g_randomizedClassProvider =
	&defaultRandomizedClassProvider;

}  // namespace

void Statistics::setRandomizedClassProvider(RandomizedClassProvider provider) {
	g_randomizedClassProvider =
		provider ? provider : &defaultRandomizedClassProvider;
}

// ---------------------------------------------------------------------------
// Save keys. Copied verbatim from Statistics.java:127-167, including the
// Java typos -- they are part of the save format (see header note).
// ---------------------------------------------------------------------------

namespace {

const char* const GOLD = "score";                                   // :127
const char* const DEEPEST = "maxDepth";                             // :128
const char* const HIGHEST = "maxAscent";                            // :129
const char* const SLAIN = "enemiesSlain";                           // :130
const char* const FOOD = "foodEaten";                               // :131
const char* const ALCHEMY = "potionsCooked";   // = itemsCrafted    // :132
const char* const PIRANHAS = "priranhas";       // = piranhasKilled  // :133
const char* const HAZARD_ASSISTS = "hazard_assists";                // :134
const char* const ANKHS = "ankhsUsed";                              // :135

const char* const PROG_SCORE = "prog_score";                        // :137
const char* const ITEM_VAL = "item_val";                            // :138
const char* const TRES_SCORE = "tres_score";                        // :139
const char* const FLR_EXPL = "flr_expl_";                           // :140
const char* const EXPL_SCORE = "expl_score";                        // :141
const char* const BOSS_SCORES = "boss_scores";                      // :142
const char* const TOT_BOSS = "tot_boss";                            // :143
const char* const QUEST_SCORES = "quest_scores";                    // :144
const char* const TOT_QUEST = "tot_quest";                          // :145
const char* const WIN_MULT = "win_mult";                            // :146
const char* const CHAL_MULT = "chal_mult";                          // :147
const char* const TOTAL_SCORE = "total_score";                      // :148

const char* const UPGRADES = "upgradesUsed";                       // :150
const char* const SNEAKS = "sneakAttacks";                         // :151
const char* const THROWN = "thrownAssists";   // = thrownAttacks    // :152

const char* const ITEM_TYPES_DISCOVERED = "item_types_discovered";  // :154

const char* const SPAWNERS = "spawnersAlive";                      // :156

const char* const DURATION = "duration";                           // :158

const char* const NO_KILLING_QUALIFIED = "qualifiedForNoKilling";           // :160
const char* const BOSS_REMAINS_QUALIFIED = "qualifiedForBossRemainsBadge"; // :161
const char* const BOSS_CHALLENGE_QUALIFIED =
	"qualifiedForBossChallengeBadge";                                       // :162
const char* const RANDOM_VICTORY_QUALIFIED = "qualifiedForRandomVictory"; // :163

const char* const AMULET = "amuletObtained";                       // :165
const char* const WON = "won";                                     // :166
const char* const ASCENDED = "ascended";                           // :167

// Java: bundle.put(FLR_EXPL+i, ...) -- string concatenation, i in [1,25].
std::string floorKey(int i) {
	return std::string(FLR_EXPL) + std::to_string(i);
}

}  // namespace

// ---------------------------------------------------------------------------
// reset() -- Java :80-125. Field-for-field, including the two things that
// are easy to get wrong:
//   * winMultiplier/chalMultiplier become 1 (not their Java field default);
//   * completedWithNoKilling is NOT reset (Java never resets it either).
// ---------------------------------------------------------------------------

void Statistics::reset() {

	goldCollected = 0;
	deepestFloor = 0;
	highestAscent = 0;
	enemiesSlain = 0;
	foodEaten = 0;
	itemsCrafted = 0;
	piranhasKilled = 0;
	hazardAssistedKills = 0;
	ankhsUsed = 0;
	itemTypesDiscovered.clear();

	progressScore = 0;
	heldItemValue = 0;
	treasureScore = 0;
	floorsExplored.clear();  // Java rebinds to a fresh SparseArray; same state
	exploreScore = 0;
	bossScores = std::vector<int32_t>(5, 0);
	totalBossScore = 0;
	questScores = std::vector<int32_t>(5, 0);
	totalQuestScore = 0;
	winMultiplier = 1.0f;
	chalMultiplier = 1.0f;
	totalScore = 0;

	upgradesUsed = 0;
	sneakAttacks = 0;
	thrownAttacks = 0;

	spawnersAlive = 0;

	duration = 0.0f;

	qualifiedForNoKilling = false;
	qualifiedForBossRemainsBadge = false;
	qualifiedForBossChallengeBadge = false;
	// Java: = GamesInProgress.randomizedClass (:117), via the seam.
	qualifiedForRandomVictoryBadge = g_randomizedClassProvider();

	vaultInjureWarned = false;

	amuletObtained = false;
	gameWon = false;
	ascended = false;

	// completedWithNoKilling: deliberately untouched, as in Java.
}

// ---------------------------------------------------------------------------
// storeInBundle -- Java :169-214.
// ---------------------------------------------------------------------------

void Statistics::storeInBundle(spd::Bundle& bundle) {
	bundle.putInt(GOLD, goldCollected);
	bundle.putInt(DEEPEST, deepestFloor);
	bundle.putInt(HIGHEST, highestAscent);
	bundle.putInt(SLAIN, enemiesSlain);
	bundle.putInt(FOOD, foodEaten);
	bundle.putInt(ALCHEMY, itemsCrafted);
	bundle.putInt(PIRANHAS, piranhasKilled);
	bundle.putInt(HAZARD_ASSISTS, hazardAssistedKills);
	bundle.putInt(ANKHS, ankhsUsed);
	// Java: bundle.put(ITEM_TYPES_DISCOVERED,
	//                  itemTypesDiscovered.toArray(new Class<?>[0]));
	bundle.putClassArray(ITEM_TYPES_DISCOVERED,
	                     itemTypesDiscovered.vec().data(),
	                     itemTypesDiscovered.vec().size());

	bundle.putInt(PROG_SCORE, progressScore);
	bundle.putInt(ITEM_VAL, heldItemValue);
	bundle.putInt(TRES_SCORE, treasureScore);
	// Java: for (int i = 1; i < 26; i++) -- only floors 1..25 are ever
	// written, even if the map holds other keys. That range is part of the
	// format and is pinned by the tests.
	for (int i = 1; i < 26; i++) {
		if (floorsExplored.containsKey(i)) {
			bundle.putFloat(floorKey(i).c_str(), floorsExplored.get(i));
		}
	}
	bundle.putInt(EXPL_SCORE, exploreScore);
	bundle.putIntArray(BOSS_SCORES, bossScores);
	bundle.putInt(TOT_BOSS, totalBossScore);
	bundle.putIntArray(QUEST_SCORES, questScores);
	bundle.putInt(TOT_QUEST, totalQuestScore);
	bundle.putFloat(WIN_MULT, winMultiplier);
	bundle.putFloat(CHAL_MULT, chalMultiplier);
	bundle.putInt(TOTAL_SCORE, totalScore);

	bundle.putInt(UPGRADES, upgradesUsed);
	bundle.putInt(SNEAKS, sneakAttacks);
	bundle.putInt(THROWN, thrownAttacks);

	bundle.putInt(SPAWNERS, spawnersAlive);

	bundle.putFloat(DURATION, duration);

	bundle.putBool(NO_KILLING_QUALIFIED, qualifiedForNoKilling);
	bundle.putBool(BOSS_REMAINS_QUALIFIED, qualifiedForBossRemainsBadge);
	bundle.putBool(BOSS_CHALLENGE_QUALIFIED, qualifiedForBossChallengeBadge);
	bundle.putBool(RANDOM_VICTORY_QUALIFIED, qualifiedForRandomVictoryBadge);

	bundle.putBool(AMULET, amuletObtained);
	bundle.putBool(WON, gameWon);
	bundle.putBool(ASCENDED, ascended);
}

// ---------------------------------------------------------------------------
// restoreFromBundle -- Java :216-269. Every unguarded read overwrites the
// field (a missing key reads as 0/false, exactly like Bundle's opt*); the
// three guarded ones (item types, boss/quest scores) keep their fallbacks.
// ---------------------------------------------------------------------------

void Statistics::restoreFromBundle(spd::Bundle& bundle) {
	goldCollected = bundle.getInt(GOLD);
	deepestFloor = bundle.getInt(DEEPEST);
	highestAscent = bundle.getInt(HIGHEST);
	enemiesSlain = bundle.getInt(SLAIN);
	foodEaten = bundle.getInt(FOOD);
	itemsCrafted = bundle.getInt(ALCHEMY);
	piranhasKilled = bundle.getInt(PIRANHAS);
	hazardAssistedKills = bundle.getInt(HAZARD_ASSISTS);
	ankhsUsed = bundle.getInt(ANKHS);

	if (bundle.contains(ITEM_TYPES_DISCOVERED)) {
		// Java: itemTypesDiscovered = new HashSet<>(Arrays.asList(...));
		// a rebind, i.e. clear + refill.
		itemTypesDiscovered.clear();
		const std::vector<spd::Class*> classes =
			bundle.getClassArray(ITEM_TYPES_DISCOVERED);
		for (spd::Class* c : classes) {
			itemTypesDiscovered.add(c);
		}
	} else {
		itemTypesDiscovered.clear();
	}

	progressScore = bundle.getInt(PROG_SCORE);
	heldItemValue = bundle.getInt(ITEM_VAL);
	treasureScore = bundle.getInt(TRES_SCORE);
	floorsExplored.clear();
	for (int i = 1; i < 26; i++) {
		if (bundle.contains(floorKey(i).c_str())) {
			floorsExplored.put(i, bundle.getFloat(floorKey(i).c_str()));
		}
	}
	exploreScore = bundle.getInt(EXPL_SCORE);
	// Java: if present, REBIND to whatever the save holds (length included);
	// else a fresh int[5].
	if (bundle.contains(BOSS_SCORES)) {
		bossScores = bundle.getIntArray(BOSS_SCORES);
	} else {
		bossScores = std::vector<int32_t>(5, 0);
	}
	totalBossScore = bundle.getInt(TOT_BOSS);
	if (bundle.contains(QUEST_SCORES)) {
		questScores = bundle.getIntArray(QUEST_SCORES);
	} else {
		questScores = std::vector<int32_t>(5, 0);
	}
	totalQuestScore = bundle.getInt(TOT_QUEST);
	winMultiplier = bundle.getFloat(WIN_MULT);
	chalMultiplier = bundle.getFloat(CHAL_MULT);
	totalScore = bundle.getInt(TOTAL_SCORE);

	upgradesUsed = bundle.getInt(UPGRADES);
	sneakAttacks = bundle.getInt(SNEAKS);
	thrownAttacks = bundle.getInt(THROWN);

	spawnersAlive = bundle.getInt(SPAWNERS);

	duration = bundle.getFloat(DURATION);

	qualifiedForNoKilling = bundle.getBoolean(NO_KILLING_QUALIFIED);
	qualifiedForBossRemainsBadge =
		bundle.getBoolean(BOSS_REMAINS_QUALIFIED);
	qualifiedForBossChallengeBadge =
		bundle.getBoolean(BOSS_CHALLENGE_QUALIFIED);
	qualifiedForRandomVictoryBadge =
		bundle.getBoolean(RANDOM_VICTORY_QUALIFIED);

	amuletObtained = bundle.getBoolean(AMULET);
	gameWon = bundle.getBoolean(WON);
	ascended = bundle.getBoolean(ASCENDED);
}

// ---------------------------------------------------------------------------
// preview -- Java :271-274. FATAL STUB (see Statistics.h).
// ---------------------------------------------------------------------------

void Statistics::preview() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Statistics::preview() needs GamesInProgress.Info, which is not "
		"ported yet. The two-line Java body (info.goldCollected = "
		"bundle.getInt(\"score\"); info.maxDepth = "
		"bundle.getInt(\"maxDepth\")) belongs to the GamesInProgress "
		"port, which owns the Info type.");
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
