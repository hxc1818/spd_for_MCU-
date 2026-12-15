// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.GamesInProgress
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/
//   GamesInProgress.java (222 lines)
//
// PORTED
//   * MAX_SLOTS (HeroClass.values().length), the slot-state cache (with
//     Java's three states: unknown, null Info, Info), curSlot, selectedClass,
//     randomizedClass and the Info struct with every field;
//   * the pure helpers: gameFolder/gameFile/depthFile (Messages.format),
//     setUnknown, delete, set()'s representable fields, and both comparators
//     (levelComparator falls back to lastPlayedComparator).
//   * randomizedClass is wired to Statistics::randomizedClassProvider, the
//     seam Statistics documents for this class.
//
// LOUD STUBS
//   * gameExists(): needs com.watabou.utils.FileUtils (directory/length
//     queries). check()/firstEmpty() reach it on a cache miss.
//   * check(): the cached-slot path is ported; the file read (and
//     Dungeon.preview, itself a stub) is refused.
//   * checkAll(): needs SPDSettings.gamesInProgressSort().
//   * set(): Hero::tier() is unported, so armorTier keeps 0; every other field
//     is Java's.
//
// REPRESENTATION DECISIONS
//   * Java's `delete(int)` is `deleteSlot(int)` (delete is a C++ keyword).
//   * Java's nullable HeroClass fields are std::optional.
//   * Info is a value type but the map stores references (Java stores object
//     references and callers mutate the cached Info).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class GamesInProgress {
public:
	// Java: public static final int MAX_SLOTS = HeroClass.values().length;
	// (:38)
	static constexpr int32_t MAX_SLOTS = actors::hero::HERO_CLASS_COUNT;

	// Java: public static class Info (:177-203).
	struct Info {
		int32_t slot = 0;

		int32_t depth = 0;
		int32_t version = 0;
		int32_t challenges = 0;

		int64_t seed = 0;
		spd::String customSeed;
		bool daily = false;
		bool dailyReplay = false;
		int64_t lastPlayed = 0;

		int32_t level = 0;
		int32_t str = 0;
		int32_t strBonus = 0;
		int32_t exp = 0;
		int32_t hp = 0;
		int32_t ht = 0;
		int32_t shld = 0;
		std::optional<actors::hero::HeroClass> heroClass;
		std::optional<actors::hero::HeroSubClass> subClass;
		int32_t armorTier = 0;

		int32_t goldCollected = 0;
		int32_t maxDepth = 0;
	};

	// Java: private static HashMap<Integer, Info> slotStates = new HashMap<>();
	// (:41). A stored null Ref is Java's stored null Info; containsKey is
	// what distinguishes it from "unknown".
	static spd::HashMap<int32_t, spd::Ref<Info>> slotStates;
	// Java: public static int curSlot; (:42)
	static int32_t curSlot;

	// Java: public static HeroClass selectedClass; (:44)
	static std::optional<actors::hero::HeroClass> selectedClass;
	// Java: public static boolean randomizedClass = false; (:45)
	static bool randomizedClass;

	// Java: public static boolean gameExists(int slot) (:52-55).
	// LOUD STUB: FileUtils.
	static bool gameExists(int slot);

	// Java: gameFolder (:57-59), gameFile (:61-63), depthFile (:65-71).
	static spd::String gameFolder(int slot);
	static spd::String gameFile(int slot);
	static spd::String depthFile(int slot, int depth, int branch);

	// Java: public static int firstEmpty() (:73-78).
	static int firstEmpty();

	// Java: public static ArrayList<Info> checkAll() (:80-96).
	static spd::ArrayList<spd::Ref<Info>> checkAll();

	// Java: public static Info check(int slot) (:98-136).
	static spd::Ref<Info> check(int slot);

	// Java: public static void set(int slot) (:138-167).
	static void set(int slot);

	// Java: public static void setUnknown(int slot) (:169-171).
	static void setUnknown(int slot);

	// Java: public static void delete(int slot) (:173-175) -- renamed because
	// `delete` is a C++ keyword.
	static void deleteSlot(int slot);

	// Java: the two Comparator<Info> objects (:205-221). Java returns an int
	// from compare(); these do too, and Java's comparator names stay.
	static int compareLevel(const Info& lhs, const Info& rhs);
	static int compareLastPlayed(const Info& lhs, const Info& rhs);

private:
	// Java's private file-name format strings (:47-50).
	static constexpr const char* GAME_FOLDER = "game%d";
	static constexpr const char* GAME_FILE = "game.dat";
	static constexpr const char* DEPTH_FILE = "depth%d.dat";
	static constexpr const char* DEPTH_BRANCH_FILE = "depth%d-branch%d.dat";
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
