// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Challenges
// (SPN v4.0.3). See Challenges.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Java: NAME_IDS (:43-53). Order is index-aligned with MASKS.
const std::array<const char*, 9> Challenges::NAME_IDS = {
	"champion_enemies",
	"stronger_bosses",
	"no_food",
	"no_armor",
	"no_healing",
	"no_herbalism",
	"swarm_intelligence",
	"darkness",
	"no_scrolls",
};

// Java: MASKS (:55-57). Note this is NOT ascending bit order -- it is the UI
// order, and it is the order activeChallenges() counts in.
const std::array<int32_t, 9> Challenges::MASKS = {
	CHAMPION_ENEMIES, STRONGER_BOSSES, NO_FOOD, NO_ARMOR, NO_HEALING,
	NO_HERBALISM, SWARM_INTELLIGENCE, DARKNESS, NO_SCROLLS,
};

namespace {

// Java: public static int challenges; (Dungeon.java:182) -- 0 initially.
int32_t defaultChallengesProvider() {
	return 0;
}

Challenges::ChallengesProvider g_challengesProvider =
	&defaultChallengesProvider;

}  // namespace

void Challenges::setChallengesProvider(ChallengesProvider provider) {
	g_challengesProvider = provider ? provider : &defaultChallengesProvider;
}

// Java: activeChallenges() (:59-61).
int32_t Challenges::activeChallenges() {
	return activeChallenges(g_challengesProvider());
}

// Java: activeChallenges(int mask) (:63-69). Counts set bits among MASKS;
// MASKS covers each bit exactly once, so this is popcount(mask & MAX_VALUE).
int32_t Challenges::activeChallenges(int32_t mask) {
	int32_t chCount = 0;
	for (int32_t ch : MASKS) {
		if ((mask & ch) != 0) chCount++;
	}
	return chCount;
}

// Java: Dungeon.isChallenged(int mask) (Dungeon.java:289).
bool Challenges::isChallenged(int32_t challenge) {
	return isChallenged(g_challengesProvider(), challenge);
}

bool Challenges::isChallenged(int32_t mask, int32_t challenge) {
	return (mask & challenge) != 0;
}

// Java: isItemBlocked(Item item) (:71-79). The only item test in the body is
// `item instanceof Dewdrop`, which the caller supplies.
bool Challenges::isItemBlocked(bool itemIsDewdrop) {
	if (isChallenged(NO_HERBALISM) && itemIsDewdrop) {
		return true;
	}
	return false;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
