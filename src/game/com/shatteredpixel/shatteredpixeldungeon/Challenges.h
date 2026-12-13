// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Challenges
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Challenges.java
//
// WHAT THIS IS: the challenge bit set. Each challenge is one bit of a single
// int mask (`Dungeon.challenges` in Java); MAX_VALUE is the union of all nine
// bits and MAX_CHALS their count. MASKS and NAME_IDS are index-aligned and
// their ORDER is user-visible (the challenge list UI and the save's challenge
// names), so both are pinned by tests/challenges/test_challenges.cpp.
//
// SEAMS for unported dependencies (function pointers, installed via set*() in
// the Random::setErrorHandler style; passing nullptr restores the default):
//
//  * Dungeon.challenges (Dungeon.java:182). activeChallenges() and
//    isChallenged(int) read it. Default: 0, Java's field initial value.
//
//  * isItemBlocked(Item) (Challenges.java:71-79) inspects the item with
//    `item instanceof Dewdrop`, but Item and Dewdrop are not ported. The port
//    takes the ONE fact the Java body derives from the item as a bool; the
//    Item port will call isItemBlocked(item instanceof Dewdrop).
//
// Dungeon.isChallenged(int mask) is Dungeon.java:289, not part of this file,
// but it is the one-line predicate every caller of this bit set needs, so it
// is provided here as an overload until Dungeon itself is ported.
#pragma once

#include <array>
#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class Challenges {
public:
	// Java: public static final int ... (:30-38). Some internal ids are
	// outdated and do not represent what the challenge does; they are kept
	// verbatim because they are the save format.
	static constexpr int32_t NO_FOOD = 1;
	static constexpr int32_t NO_ARMOR = 2;
	static constexpr int32_t NO_HEALING = 4;
	static constexpr int32_t NO_HERBALISM = 8;
	static constexpr int32_t SWARM_INTELLIGENCE = 16;
	static constexpr int32_t DARKNESS = 32;
	static constexpr int32_t NO_SCROLLS = 64;
	static constexpr int32_t CHAMPION_ENEMIES = 128;
	static constexpr int32_t STRONGER_BOSSES = 256;

	static constexpr int32_t MAX_VALUE = 511;
	static constexpr int32_t MAX_CHALS = 9;

	// Java: public static final String[] NAME_IDS (:43-53).
	static const std::array<const char*, 9> NAME_IDS;

	// Java: public static final int[] MASKS (:55-57).
	static const std::array<int32_t, 9> MASKS;

	// Java: activeChallenges() (:59-61) reads Dungeon.challenges.
	static int32_t activeChallenges();

	// Java: activeChallenges(int mask) (:63-69).
	static int32_t activeChallenges(int32_t mask);

	// Java: Dungeon.isChallenged(int mask) (Dungeon.java:289), reading the
	// Dungeon.challenges seam.
	static bool isChallenged(int32_t challenge);

	// The pure predicate: (mask & challenge) != 0.
	static bool isChallenged(int32_t mask, int32_t challenge);

	// Java: isItemBlocked(Item item) (:71-79), with `item instanceof Dewdrop`
	// supplied by the caller (see the header note).
	static bool isItemBlocked(bool itemIsDewdrop);

	// ----------------------------------------------------------------
	// SEAM: Dungeon.challenges (Dungeon.java:182).
	// ----------------------------------------------------------------
	typedef int32_t (*ChallengesProvider)();
	static void setChallengesProvider(ChallengesProvider provider);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
